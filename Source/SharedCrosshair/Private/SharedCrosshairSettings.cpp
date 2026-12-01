// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedCrosshairSettings.h"

USharedCrosshairSettings::USharedCrosshairSettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("SharedCrosshair");

	DefaultProfile.ProfileName = TEXT("Default");

	BarsMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/SharedCrosshair/SharedCrosshair/Materials/M_UI_Crosshair_Lines.M_UI_Crosshair_Lines")));
	DotMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/SharedCrosshair/SharedCrosshair/Materials/M_UI_Crosshair_Dot.M_UI_Crosshair_Dot")));
	CircleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/SharedCrosshair/SharedCrosshair/Materials/M_UI_Crosshair_Circle.M_UI_Crosshair_Circle")));
}
