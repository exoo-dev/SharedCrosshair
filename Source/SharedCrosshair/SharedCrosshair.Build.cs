// Copyright 2026 Nicolas Pauchet. All rights reserved.

using UnrealBuildTool;

public class SharedCrosshair : ModuleRules
{
	public SharedCrosshair(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"SlateCore",
			"UMG",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Json",
			"JsonUtilities",
		});
	}
}
