// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class GTAIndiaTarget : TargetRules
{
	public GTAIndiaTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[]
		{
			"GTAIndiaCore",
			"GTAIndiaVehicles",
			"GTAIndiaCombat",
			"GTAIndiaWorld",
			"GTAIndiaAI",
			"GTAIndiaMissions",
			"GTAIndiaUI"
		});
	}
}
