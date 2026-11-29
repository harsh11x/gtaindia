// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaAI : ModuleRules
{
	public GTAIndiaAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			// Pedestrian placement comes from the city generator's footpath anchors.
			"GTAIndiaWorld"
		});
	}
}
