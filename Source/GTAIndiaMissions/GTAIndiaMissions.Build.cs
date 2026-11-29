// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaMissions : ModuleRules
{
	public GTAIndiaMissions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			// Story scenes drive the player pawn, its body and its status component.
			"GTAIndiaCombat",
			// The police SUV and the city's traffic actors.
			"GTAIndiaWorld"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			// Cinematic subtitle/letterbox/objective state shared with the HUD.
			"GTAIndiaCore"
		});
	}
}
