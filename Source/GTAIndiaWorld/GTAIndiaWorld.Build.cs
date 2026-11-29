// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaWorld : ModuleRules
{
	public GTAIndiaWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});
	}
}
