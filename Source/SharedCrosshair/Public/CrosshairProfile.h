// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "CrosshairProfile.generated.h"

/** Shape mode used when rendering crosshair lines. */
UENUM(BlueprintType)
enum class ECrosshairLinesShape : uint8
{
	Standard UMETA(DisplayName = "Standard"),
	TShape UMETA(DisplayName = "T-Shape"),
	YShape UMETA(DisplayName = "Y-Shape"),
};

/** 
 * Serializable crosshair visual settings used by the renderer, preview widget, and profile subsystem.
 * Feel free to modify the Clamps and the Sanitize() function to your needs and match you setting menu range values.
 */
USTRUCT(BlueprintType)
struct FCrosshairProfile
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FName ProfileName = NAME_None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bScaleWithDPI = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0", ClampMax="360", UIMin="0", UIMax="360"))
	int32 RotationDegrees = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bEnableLines = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bEnableDynamicLines = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	ECrosshairLinesShape LinesShape = ECrosshairLinesShape::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="1", ClampMax="50", UIMin="1", UIMax="50"))
	int32 LineLength = 8;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0", ClampMax="50", UIMin="0", UIMax="50"))
	int32 LineGap = 6;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="1", ClampMax="20", UIMin="1", UIMax="20"))
	int32 LineThickness = 2;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0", ClampMax="4", UIMin="0", UIMax="4"))
	int32 LineOutlineThickness = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0.0", ClampMax="5.0", UIMin="0.0", UIMax="5.0"))
	float LineBlur = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor LineColor = FLinearColor::Red;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor LineOutlineColor = FLinearColor::Black;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bEnableDot = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="1", ClampMax="50", UIMin="1", UIMax="50"))
	int32 DotSize = 4;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0", ClampMax="4", UIMin="0", UIMax="4"))
	int32 DotOutlineThickness = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0.0", ClampMax="5.0", UIMin="0.0", UIMax="5.0"))
	float DotBlur = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor DotColor = FLinearColor::Red;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor DotOutlineColor = FLinearColor::Black;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bEnableCircle = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	bool bEnableDynamicCircle = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="1", ClampMax="20", UIMin="1", UIMax="20"))
	int32 CircleThickness = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="1", ClampMax="100", UIMin="1", UIMax="100"))
	int32 CircleRadius = 10;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0", ClampMax="4", UIMin="0", UIMax="4"))
	int32 CircleOutlineThickness = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile", meta=(ClampMin="0.0", ClampMax="5.0", UIMin="0.0", UIMax="5.0"))
	float CircleBlur = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor CircleColor = FLinearColor::Red;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair Profile")
	FLinearColor CircleOutlineColor = FLinearColor::Black;
	
	void Sanitize();
};
