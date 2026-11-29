// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class GTAIndiaEditorTarget : TargetRules
{
	public GTAIndiaEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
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
