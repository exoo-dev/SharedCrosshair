// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrosshairProfile.h"
#include "CrosshairWidget.generated.h"

class UCrosshairProfileSubsystem;
class UImage;
class UMaterialInstanceDynamic;
class UOverlay;
class USizeBox;

/** UMG crosshair renderer that composes lines, dot, and circle material layers. */
UCLASS(DisplayName="Crosshair")
class SHAREDCROSSHAIR_API UCrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCrosshairWidget(const FObjectInitializer& ObjectInitializer);

	/** Sets the crosshair profile rendered by this widget. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Widget")
	void SetCrosshairProfile(const FCrosshairProfile& NewProfile);

	/** Returns the sanitized profile currently rendered by this widget. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Widget")
	FCrosshairProfile GetCrosshairProfile() const { return CrosshairProfile; }

	/** Sets dynamic spread from a normalized 0-1 value and the configured default maximum. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Widget")
	void SetCrosshairCurrentSpreadPercent(float NewSpreadPercent);

	/** Sets dynamic spread in profile pixels before optional DPI scaling. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Widget")
	void SetCrosshairCurrentSpreadAmount(float NewSpreadAmount);

	/** Applies a local UMG translation suitable for weapon sway and recoil. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Widget")
	void SetCrosshairOffset(FVector2D NewOffset);

	/** Shows or hides all rendered crosshair layers. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Widget")
	void SetDrawCrosshair(bool bNewDrawCrosshair);

public:
	virtual bool Initialize() override;
	virtual void SynchronizeProperties() override;
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

#if WITH_EDITOR || WITH_EDITORONLY_DATA
	virtual const FText GetPaletteCategory() override
	{
		return NSLOCTEXT("SharedCrosshair", "WidgetPaletteCategory", "Shared Framework");
	}
#endif
	
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Profile rendered directly or supplied by UCrosshairProfileSubsystem. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crosshair Widget", meta=(AllowPrivateAccess="true"))
	FCrosshairProfile CrosshairProfile;

	/** When true, this widget ignores UCrosshairProfileSubsystem and renders CrosshairProfile directly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crosshair Widget", meta=(AllowPrivateAccess="true"))
	bool bUseManualCrosshairProfile = false;

	/** Enables or disables crosshair rendering without changing the active profile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crosshair Widget", meta=(AllowPrivateAccess="true"))
	bool bDrawCrosshair = true;

	/** Root square that controls the crosshair's layout footprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Crosshair Widget|Internal", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USizeBox> CrosshairSizeBox = nullptr;

	/** Shared layer container. */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> CrosshairOverlay = nullptr;

	/** Material image used to render the dot. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Crosshair Widget|Internal", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UImage> DotLayer = nullptr;

	/** Material image used to render the circle. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Crosshair Widget|Internal", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UImage> RingLayer = nullptr;

	/** Material image used to render standard, T-shaped, and rotated line shapes. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Crosshair Widget|Internal", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UImage> LinesLayer = nullptr;

	/** Dynamic material instance used by LinesLayer. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LinesMID = nullptr;

	/** Dynamic material instance used by DotLayer. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DotMID = nullptr;

	/** Dynamic material instance used by RingLayer. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CircleMID = nullptr;

	/** Profile subsystem used while manual profile mode is disabled. */
	UPROPERTY(Transient)
	TObjectPtr<UCrosshairProfileSubsystem> ProfileSubsystem = nullptr;

	UFUNCTION()
	void HandleSelectedProfileChanged(FName ProfileName, const FCrosshairProfile& Profile);

	UFUNCTION()
	void HandleProfileSaved(const FCrosshairProfile& Profile);

	void BuildWidgetHierarchy();
	void EnsureMaterialInstances();
	void BindProfileSubsystem();
	void UnbindProfileSubsystem();
	void RefreshCrosshair();
	float GetViewportDPIScale() const;
	static float GetDefaultMaxDynamicSpreadAmount();

	float CurrentSpreadAmount = 0.0f;
	float CachedViewportDPIScale = 0.0f;
};
