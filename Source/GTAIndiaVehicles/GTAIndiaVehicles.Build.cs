// Copyright (c) Chowk Interactive. All rights reserved.

using UnrealBuildTool;

public class GTAIndiaVehicles : ModuleRules
{
	public GTAIndiaVehicles(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// GTAIndiaCore owns shared contracts (vehicle entry interface, movement settings).
		// Core never depends on this module, so the graph stays acyclic.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GTAIndiaCore"
		});

		// Chaos is the default physics backend in UE5; flag it explicitly for the rigid body.
		SetupModulePhysicsSupport(Target);
	}
}
