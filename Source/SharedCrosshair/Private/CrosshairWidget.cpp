// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "CrosshairWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Engine/GameInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SharedCrosshairSettings.h"
#include "SharedCrosshairLog.h"
#include "CrosshairProfileSubsystem.h"

/** Private helpers used to translate profile values into pixel-snapped material parameters.*/
namespace CrosshairWidgetParameters
{
	// Material parameter names shared by all crosshair layer materials.
	const FName DrawSize(TEXT("DrawSize"));
	const FName CenterTexel(TEXT("CenterTexel"));

	// Odd line thickness needs an odd canvas so the shared center lands on a texel center.
	int32 MakeOdd(int32 Value)
	{
		return (Value % 2) == 0 ? Value + 1 : Value;
	}

	// Even line thickness uses an even canvas so the shared center lands between texels.
	int32 MakeEven(int32 Value)
	{
		return (Value % 2) == 0 ? Value : Value + 1;
	}

	bool IsOddDimension(float Value)
	{
		const int32 RoundedValue = FMath::Max(FMath::RoundToInt(Value), 1);
		return (RoundedValue % 2) != 0;
	}

	// Snaps a positive distance from a phased center, then returns the effective distance from that center.
	float SnapPositiveEdge(float Center, float Distance)
	{
		return FMath::Max(FMath::RoundToFloat(Center + FMath::Max(0.0f, Distance)) - Center, 0.0f);
	}

	// Quantizes scalar dimensions that are not derived from a center/edge pair.
	float QuantizeDimension(float Value, float Minimum)
	{
		return FMath::Max(FMath::RoundToFloat(Value), Minimum);
	}

	// Dot materials are distance-field based, so stable dot shapes depend on radius thresholds instead of integer edges.
	float QuantizeDotRadius(float ScaledSize, bool bUseOddCanvas)
	{
		const float TargetSize = FMath::Max(ScaledSize, 1.0f);

		static constexpr float OddDotRadiusByStep[] =
		{
			0.50f,
			1.10f,
			1.42f,
			2.10f,
			2.30f,
			2.90f,
			3.10f,
			3.20f,
			3.65f,
			4.10f,
			4.17f,
			4.29f,
			4.52f,
			5.05f,
			5.15f,
			5.44f,
			5.71f,
			5.88f,
			6.05f,
			6.13f,
			6.37f,
			6.45f,
			6.76f,
			7.05f,
			7.12f,
			7.26f,
			7.33f,
			7.67f,
			7.86f,
			8.05f,
			8.11f,
			8.30f,
			8.54f,
			8.59f,
			8.65f,
			8.99f,
			9.05f, 
			9.11f,
			9.27f,
			9.48f,
			9.54f,
			9.90f,
			9.95f,
			10.05f,
			10.10f,
			10.25f,
			10.35f,
			10.49f,
			10.68f,
			10.82f,
		};

		static constexpr float EvenDotRadiusByStep[] =
		{
			0.80f,
			1.60f,
			2.15f,
			2.60f,
			2.95f,
			3.60f,
			3.85f,
			4.00f,
			4.35f,
			4.75f,
			5.00f,
			5.20f,
			5.57f,
			5.75f,
			6.09f,
			6.41f,
			6.57f,
			6.72f,
			7.01f,
			7.16f,
			7.43f,
			7.57f,
			7.70f,
			7.83f,
			7.96f,
			8.33f,
			8.56f,
			8.68f,
			8.80f,
			8.91f,
			9.24f,
			9.35f,
			9.56f,
			9.67f,
			9.87f,
			9.97f,
			10.17f,
			10.56f,
			10.66f,
			10.75f,
			10.84f,
			11.03f,
			11.12f,
			11.39f,
			11.47f,
			11.56f,
			11.65f,
			11.82f,
			11.90f,
			12.07f,
		};

		const int32 StepIndex = FMath::Clamp(FMath::CeilToInt(TargetSize) - 1,0,UE_ARRAY_COUNT(OddDotRadiusByStep) - 1);

		return bUseOddCanvas ? OddDotRadiusByStep[StepIndex] : EvenDotRadiusByStep[StepIndex];
	}

	// Effective, pixel-snapped geometry sent to the material instances for one refresh.
	struct FCrosshairWidgetGeometry
	{
		float CanvasSize = 2.0f;
		FVector2D DrawSize = FVector2D(2.0f, 2.0f);
		FVector2D LinesCenterTexel = FVector2D(1.0f, 1.0f);
		FVector2D DotCenterTexel = FVector2D(1.0f, 1.0f);
		FVector2D CircleCenterTexel = FVector2D(1.0f, 1.0f);

		float LineLength = 1.0f;
		float LineThickness = 1.0f;
		float LineGap = 0.0f;
		float LineOutlineThickness = 0.0f;
		float LineBlur = 0.0f;

		float DotRadius = 1.0f;
		float DotOutlineThickness = 0.0f;
		float DotBlur = 0.0f;

		float CircleRadius = 1.0f;
		float CircleThickness = 1.0f;
		float CircleOutlineThickness = 0.0f;
		float CircleBlur = 0.0f;
	};

	// Computes all material geometry once so canvas size, shared center phase, and layer parameters cannot drift.
	FCrosshairWidgetGeometry BuildGeometry(const FCrosshairProfile& Profile, float CurrentSpreadAmount, float ParameterScale)
	{
		FCrosshairWidgetGeometry Geometry;

		const float DynamicLineSpread = Profile.bEnableDynamicLines ? CurrentSpreadAmount : 0.0f;
		const float DynamicCircleSpread = Profile.bEnableDynamicCircle ? CurrentSpreadAmount : 0.0f;

		const float ScaledLineLength = FMath::Max(static_cast<float>(Profile.LineLength) * ParameterScale, 1.0f);
		const float ScaledLineThickness = FMath::Max(static_cast<float>(Profile.LineThickness) * ParameterScale, 1.0f);
		const float ScaledLineGap = FMath::Max((static_cast<float>(Profile.LineGap) + DynamicLineSpread) * ParameterScale, 0.0f);
		const float ScaledLineOutlineThickness = FMath::Max(static_cast<float>(Profile.LineOutlineThickness) * ParameterScale, 0.0f);

		const float ScaledDotSize = FMath::Max(static_cast<float>(Profile.DotSize) * ParameterScale, 1.0f);
		const float ScaledDotOutlineThickness = FMath::Max(static_cast<float>(Profile.DotOutlineThickness) * ParameterScale, 0.0f);

		const float ScaledCircleRadius = FMath::Max((static_cast<float>(Profile.CircleRadius) + DynamicCircleSpread) * ParameterScale, 1.0f);
		const float ScaledCircleThickness = FMath::Max(static_cast<float>(Profile.CircleThickness) * ParameterScale, 1.0f);
		const float ScaledCircleOutlineThickness = FMath::Max(static_cast<float>(Profile.CircleOutlineThickness) * ParameterScale, 0.0f);

		// Lines define canvas parity when present because dot/circle must remain centered on the bars.
		bool bUseOddCanvas = false;
		if (Profile.bEnableLines)
		{
			bUseOddCanvas = IsOddDimension(ScaledLineThickness);
		}
		else if (Profile.bEnableDot)
		{
			bUseOddCanvas = IsOddDimension(ScaledDotSize);
		}
		else if (Profile.bEnableCircle)
		{
			bUseOddCanvas = IsOddDimension(ScaledCircleThickness);
		}

		const float SharedPhase = bUseOddCanvas ? 0.5f : 0.0f;

		Geometry.LineThickness = SnapPositiveEdge(SharedPhase, ScaledLineThickness * 0.5f) * 2.0f;
		Geometry.LineOutlineThickness = QuantizeDimension(ScaledLineOutlineThickness, 0.0f);
		Geometry.LineGap = SnapPositiveEdge(SharedPhase, ScaledLineGap);
		const float LineTipEdge = SnapPositiveEdge(SharedPhase, ScaledLineGap + ScaledLineLength);
		Geometry.LineLength = FMath::Max(LineTipEdge - Geometry.LineGap, 1.0f);
		Geometry.LineBlur = Profile.LineBlur + 0.5f;

		Geometry.DotRadius = QuantizeDotRadius(ScaledDotSize, bUseOddCanvas);
		Geometry.DotOutlineThickness = QuantizeDimension(ScaledDotOutlineThickness, 0.0f);
		Geometry.DotBlur = Profile.DotBlur + 0.5f;

		Geometry.CircleRadius = QuantizeDimension(ScaledCircleRadius, 1.0f);
		Geometry.CircleThickness = SnapPositiveEdge(SharedPhase, ScaledCircleThickness * 0.5f) * 2.0f;
		Geometry.CircleOutlineThickness = QuantizeDimension(ScaledCircleOutlineThickness, 0.0f);
		Geometry.CircleBlur = Profile.CircleBlur + 0.5f;

		float MaximumRadius = 1.0f;
		if (Profile.bEnableLines)
		{
			MaximumRadius = FMath::Max(MaximumRadius, Geometry.LineGap + Geometry.LineLength + Geometry.LineOutlineThickness + Geometry.LineBlur + 1.0f);
		}
		if (Profile.bEnableDot)
		{
			MaximumRadius = FMath::Max(MaximumRadius, Geometry.DotRadius + Geometry.DotOutlineThickness + Geometry.DotBlur + 1.0f);
		}
		if (Profile.bEnableCircle)
		{
			MaximumRadius = FMath::Max(MaximumRadius, Geometry.CircleRadius + Geometry.CircleThickness * 0.5f + Geometry.CircleOutlineThickness + Geometry.CircleBlur + 1.0f);
		}

		int32 CanvasSize = FMath::Max(2, FMath::CeilToInt(MaximumRadius) * 2);
		CanvasSize = bUseOddCanvas ? MakeOdd(CanvasSize) : MakeEven(CanvasSize);
		const float BaseCenter = static_cast<float>(CanvasSize) * 0.5f;

		Geometry.CanvasSize = static_cast<float>(CanvasSize);
		Geometry.DrawSize = FVector2D(Geometry.CanvasSize, Geometry.CanvasSize);
		const FVector2D SharedCenterTexel(BaseCenter, BaseCenter);
		Geometry.LinesCenterTexel = SharedCenterTexel;
		Geometry.DotCenterTexel = SharedCenterTexel;
		Geometry.CircleCenterTexel = SharedCenterTexel;

		return Geometry;
	}
}

UCrosshairWidget::UCrosshairWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetPixelSnapping(EWidgetPixelSnapping::SnapToPixel);
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

TSharedRef<SWidget> UCrosshairWidget::RebuildWidget()
{
	BuildWidgetHierarchy();
	return Super::RebuildWidget();
}

void UCrosshairWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildWidgetHierarchy();
	EnsureMaterialInstances();
}

void UCrosshairWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime() || bUseManualCrosshairProfile)
	{
		CrosshairProfile.Sanitize();
		EnsureMaterialInstances();
		RefreshCrosshair();
	}
}

void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindProfileSubsystem();

	if (!bUseManualCrosshairProfile && ProfileSubsystem)
	{
		SetCrosshairProfile(ProfileSubsystem->GetSelectedProfileOrDefault());
	}
	else
	{
		SetCrosshairProfile(CrosshairProfile);
	}
}

void UCrosshairWidget::NativeDestruct()
{
	UnbindProfileSubsystem();
	Super::NativeDestruct();
}

void UCrosshairWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float ViewportDPIScale = GetViewportDPIScale();
	if (!FMath::IsNearlyEqual(CachedViewportDPIScale, ViewportDPIScale))
	{
		CachedViewportDPIScale = ViewportDPIScale;
		RefreshCrosshair();
	}
}

#if WITH_EDITOR
void UCrosshairWidget::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CrosshairProfile.Sanitize();
	EnsureMaterialInstances();
	RefreshCrosshair();
}
#endif

void UCrosshairWidget::SetCrosshairProfile(const FCrosshairProfile& NewProfile)
{
	CrosshairProfile = NewProfile;
	CrosshairProfile.Sanitize();
	EnsureMaterialInstances();
	RefreshCrosshair();
}

void UCrosshairWidget::SetCrosshairCurrentSpreadPercent(float NewSpreadPercent)
{
	SetCrosshairCurrentSpreadAmount(FMath::Clamp(NewSpreadPercent, 0.0f, 1.0f) * GetDefaultMaxDynamicSpreadAmount());
}

void UCrosshairWidget::SetCrosshairCurrentSpreadAmount(float NewSpreadAmount)
{
	const float ClampedSpread = FMath::Max(0.0f, NewSpreadAmount);
	if (!FMath::IsNearlyEqual(CurrentSpreadAmount, ClampedSpread))
	{
		CurrentSpreadAmount = ClampedSpread;
		RefreshCrosshair();
	}
}

void UCrosshairWidget::SetCrosshairOffset(FVector2D NewOffset)
{
	SetRenderTranslation(NewOffset);
}

void UCrosshairWidget::SetDrawCrosshair(bool bNewDrawCrosshair)
{
	bDrawCrosshair = bNewDrawCrosshair;
	SetVisibility(bDrawCrosshair ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

bool UCrosshairWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (!bResult && !HasAnyFlags(RF_ClassDefaultObject))
	{
		BuildWidgetHierarchy();
	}
	return bResult;
}

void UCrosshairWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (IsDesignTime())
	{
		CrosshairProfile.Sanitize();
		EnsureMaterialInstances();
		RefreshCrosshair();
	}
}

void UCrosshairWidget::HandleSelectedProfileChanged(FName ProfileName, const FCrosshairProfile& Profile)
{
	if (!bUseManualCrosshairProfile)
	{
		SetCrosshairProfile(Profile);
	}
}

void UCrosshairWidget::HandleProfileSaved(const FCrosshairProfile& Profile)
{
	if (bUseManualCrosshairProfile || !ProfileSubsystem)
	{
		return;
	}

	FString SelectedProfileName;
	if (ProfileSubsystem->GetSelectedProfileName(SelectedProfileName) && SelectedProfileName == Profile.ProfileName.ToString())
	{
		SetCrosshairProfile(Profile);
	}
}

void UCrosshairWidget::BuildWidgetHierarchy()
{
	if (!WidgetTree)
	{
		if (HasAnyFlags(RF_ClassDefaultObject))
		{
			return; // never build on the CDO
		}
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("CrosshairWidgetTree"), RF_Transient);
	}

	if (WidgetTree->RootWidget)
	{
		CrosshairSizeBox = Cast<USizeBox>(WidgetTree->FindWidget(TEXT("CrosshairSizeBox")));
		CrosshairOverlay = Cast<UOverlay>(WidgetTree->FindWidget(TEXT("CrosshairOverlay")));
		DotLayer = Cast<UImage>(WidgetTree->FindWidget(TEXT("DotLayer")));
		RingLayer = Cast<UImage>(WidgetTree->FindWidget(TEXT("RingLayer")));
		LinesLayer = Cast<UImage>(WidgetTree->FindWidget(TEXT("LinesLayer")));

		if (!CrosshairSizeBox || !CrosshairOverlay || !DotLayer || !RingLayer || !LinesLayer)
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("CrosshairWidget has a custom widget tree, but its required named widgets are missing."));
		}
		else
		{
			DotLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			RingLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			LinesLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			LinesLayer->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		}
		return;
	}

	CrosshairSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CrosshairSizeBox"));
	CrosshairOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("CrosshairOverlay"));
	DotLayer = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("DotLayer"));
	RingLayer = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("RingLayer"));
	LinesLayer = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("LinesLayer"));

	WidgetTree->RootWidget = CrosshairSizeBox;
	CrosshairSizeBox->SetContent(CrosshairOverlay);

	auto AddLayer = [this](UImage* Layer)
	{
		UOverlaySlot* Slot = CrosshairOverlay->AddChildToOverlay(Layer);
		Slot->SetHorizontalAlignment(HAlign_Fill);
		Slot->SetVerticalAlignment(VAlign_Fill);
		Layer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	};

	AddLayer(LinesLayer);
	AddLayer(RingLayer);
	AddLayer(DotLayer);
	LinesLayer->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

void UCrosshairWidget::EnsureMaterialInstances()
{
	BuildWidgetHierarchy();
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	if (!Settings)
	{
		return;
	}

	if (!LinesMID && LinesLayer)
	{
		if (UMaterialInterface* Material = Settings->BarsMaterial.LoadSynchronous())
		{
			LinesMID = UMaterialInstanceDynamic::Create(Material, this);
			LinesLayer->SetBrushFromMaterial(LinesMID);
		}
		else
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("CrosshairWidget failed to load lines material '%s'."), *Settings->BarsMaterial.ToSoftObjectPath().ToString());
		}
	}

	if (!DotMID && DotLayer)
	{
		if (UMaterialInterface* Material = Settings->DotMaterial.LoadSynchronous())
		{
			DotMID = UMaterialInstanceDynamic::Create(Material, this);
			DotLayer->SetBrushFromMaterial(DotMID);
		}
		else
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("CrosshairWidget failed to load dot material '%s'."), *Settings->DotMaterial.ToSoftObjectPath().ToString());
		}
	}

	if (!CircleMID && RingLayer)
	{
		if (UMaterialInterface* Material = Settings->CircleMaterial.LoadSynchronous())
		{
			CircleMID = UMaterialInstanceDynamic::Create(Material, this);
			RingLayer->SetBrushFromMaterial(CircleMID);
		}
		else
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("CrosshairWidget failed to load circle material '%s'."), *Settings->CircleMaterial.ToSoftObjectPath().ToString());
		}
	}
}

void UCrosshairWidget::BindProfileSubsystem()
{
	UnbindProfileSubsystem();
	if (bUseManualCrosshairProfile || !GetGameInstance())
	{
		return;
	}

	ProfileSubsystem = GetGameInstance()->GetSubsystem<UCrosshairProfileSubsystem>();
	if (ProfileSubsystem)
	{
		ProfileSubsystem->OnSelectedProfileChanged.AddUniqueDynamic(this, &UCrosshairWidget::HandleSelectedProfileChanged);
		ProfileSubsystem->OnProfileSaved.AddUniqueDynamic(this, &UCrosshairWidget::HandleProfileSaved);
	}
}

void UCrosshairWidget::UnbindProfileSubsystem()
{
	if (ProfileSubsystem)
	{
		ProfileSubsystem->OnSelectedProfileChanged.RemoveDynamic(this, &UCrosshairWidget::HandleSelectedProfileChanged);
		ProfileSubsystem->OnProfileSaved.RemoveDynamic(this, &UCrosshairWidget::HandleProfileSaved);
		ProfileSubsystem = nullptr;
	}
}

void UCrosshairWidget::RefreshCrosshair()
{
	if (!CrosshairSizeBox || !LinesLayer || !DotLayer || !RingLayer)
	{
		return;
	}

	const float ViewportDPIScale = GetViewportDPIScale();
	const float ParameterScale = CrosshairProfile.bScaleWithDPI ? ViewportDPIScale : 1.0f;
	const CrosshairWidgetParameters::FCrosshairWidgetGeometry Geometry = CrosshairWidgetParameters::BuildGeometry(CrosshairProfile, CurrentSpreadAmount, ParameterScale);
	const float LocalCanvasSize = Geometry.CanvasSize / ViewportDPIScale;

	CrosshairSizeBox->SetWidthOverride(LocalCanvasSize);
	CrosshairSizeBox->SetHeightOverride(LocalCanvasSize);
	SetDrawCrosshair(bDrawCrosshair);

	if (LinesMID)
	{
		LinesMID->SetVectorParameterValue(CrosshairWidgetParameters::DrawSize, FLinearColor(Geometry.DrawSize.X, Geometry.DrawSize.Y, 0.0f, 0.0f));
		LinesMID->SetVectorParameterValue(CrosshairWidgetParameters::CenterTexel, FLinearColor(Geometry.LinesCenterTexel.X, Geometry.LinesCenterTexel.Y, 0.0f, 0.0f));
		LinesMID->SetScalarParameterValue(TEXT("LineLength"), Geometry.LineLength);
		LinesMID->SetScalarParameterValue(TEXT("LineThickness"), Geometry.LineThickness);
		LinesMID->SetScalarParameterValue(TEXT("LineGap"), Geometry.LineGap);
		LinesMID->SetScalarParameterValue(TEXT("LineOutlineThickness"), Geometry.LineOutlineThickness);
		LinesMID->SetScalarParameterValue(TEXT("LineBlur"), Geometry.LineBlur);
		LinesMID->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(static_cast<uint8>(CrosshairProfile.LinesShape)));
		LinesMID->SetVectorParameterValue(TEXT("LineColor"), CrosshairProfile.LineColor);
		LinesMID->SetVectorParameterValue(TEXT("LineOutlineColor"), CrosshairProfile.LineOutlineColor);
	}

	if (DotMID)
	{
		DotMID->SetVectorParameterValue(CrosshairWidgetParameters::DrawSize, FLinearColor(Geometry.DrawSize.X, Geometry.DrawSize.Y, 0.0f, 0.0f));
		DotMID->SetVectorParameterValue(CrosshairWidgetParameters::CenterTexel, FLinearColor(Geometry.DotCenterTexel.X, Geometry.DotCenterTexel.Y, 0.0f, 0.0f));
		DotMID->SetScalarParameterValue(TEXT("DotRadius"), Geometry.DotRadius);
		DotMID->SetScalarParameterValue(TEXT("DotOutlineThickness"), Geometry.DotOutlineThickness);
		DotMID->SetScalarParameterValue(TEXT("DotBlur"), Geometry.DotBlur);
		DotMID->SetVectorParameterValue(TEXT("DotColor"), CrosshairProfile.DotColor);
		DotMID->SetVectorParameterValue(TEXT("DotOutlineColor"), CrosshairProfile.DotOutlineColor);
	}

	if (CircleMID)
	{
		CircleMID->SetVectorParameterValue(CrosshairWidgetParameters::DrawSize, FLinearColor(Geometry.DrawSize.X, Geometry.DrawSize.Y, 0.0f, 0.0f));
		CircleMID->SetVectorParameterValue(CrosshairWidgetParameters::CenterTexel, FLinearColor(Geometry.CircleCenterTexel.X, Geometry.CircleCenterTexel.Y, 0.0f, 0.0f));
		CircleMID->SetScalarParameterValue(TEXT("CircleRadius"), Geometry.CircleRadius);
		CircleMID->SetScalarParameterValue(TEXT("CircleThickness"), Geometry.CircleThickness);
		CircleMID->SetScalarParameterValue(TEXT("CircleOutlineThickness"), Geometry.CircleOutlineThickness);
		CircleMID->SetScalarParameterValue(TEXT("CircleBlur"), Geometry.CircleBlur);
		CircleMID->SetVectorParameterValue(TEXT("CircleColor"), CrosshairProfile.CircleColor);
		CircleMID->SetVectorParameterValue(TEXT("CircleOutlineColor"), CrosshairProfile.CircleOutlineColor);
	}

	LinesLayer->SetVisibility(CrosshairProfile.bEnableLines ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	DotLayer->SetVisibility(CrosshairProfile.bEnableDot ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	RingLayer->SetVisibility(CrosshairProfile.bEnableCircle ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	LinesLayer->SetRenderTransformAngle(0.0f);
	SetRenderTransformAngle(static_cast<float>(CrosshairProfile.RotationDegrees));
}

float UCrosshairWidget::GetViewportDPIScale() const
{
	return FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f);
}

float UCrosshairWidget::GetDefaultMaxDynamicSpreadAmount()
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	return Settings ? static_cast<float>(Settings->DefaultMaxDynamicSpreadAmount) : 0.0f;
}
