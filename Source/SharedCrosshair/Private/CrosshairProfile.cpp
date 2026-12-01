// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "CrosshairProfile.h"

void FCrosshairProfile::Sanitize()
{
	RotationDegrees = FMath::Clamp(RotationDegrees, 0, 360);

	LineLength = FMath::Clamp(LineLength, 1, 50);
	LineThickness = FMath::Clamp(LineThickness, 1, 50);
	LineGap = FMath::Clamp(LineGap, 0, 50);
	LineOutlineThickness = FMath::Clamp(LineOutlineThickness, 0, 4);
	LineBlur = FMath::Clamp(LineBlur, 0.0f, 5.0f);
	LineColor = LineColor.GetClamped();
	LineOutlineColor = LineOutlineColor.GetClamped();
	
	DotSize = FMath::Clamp(DotSize, 1, 50);
	DotOutlineThickness = FMath::Clamp(DotOutlineThickness, 0, 4);
	DotBlur = FMath::Clamp(DotBlur, 0.0f, 5.0f);
	DotColor = DotColor.GetClamped();
	DotOutlineColor = DotOutlineColor.GetClamped();
	
	CircleThickness = FMath::Clamp(CircleThickness, 1, 20);
	CircleRadius = FMath::Clamp(CircleRadius, 1, 100);
	CircleOutlineThickness = FMath::Clamp(CircleOutlineThickness, 0, 4);
	CircleBlur = FMath::Clamp(CircleBlur, 0.0f, 5.0f);
	CircleColor = CircleColor.GetClamped();
	CircleOutlineColor = CircleOutlineColor.GetClamped();
}
