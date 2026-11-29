// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaUI : ModuleRules
{
	public GTAIndiaUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			// HUD reads health/armour/wanted/weapons from the player status component.
			"GTAIndiaCombat",
			// Minimap draws districts and roads from the city generator.
			"GTAIndiaWorld"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			// The player character type for the HUD lookup.
			"GTAIndiaCore"
		});
	}
}
