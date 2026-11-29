// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaCombat : ModuleRules
{
	public GTAIndiaCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			// The player character extends AGTAIndiaCharacterBase.
			"GTAIndiaCore"
		});
	}
}
