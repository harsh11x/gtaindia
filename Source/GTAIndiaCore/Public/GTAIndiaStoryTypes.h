// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GTAIndiaStoryTypes.generated.h"

/**
 * Poses the primitive story body can hold. The opening cutscene drives these directly; the player
 * pawn uses Idle/Walk from its ground speed.
 */
UENUM(BlueprintType)
enum class EGTAIndiaBodyPose : uint8
{
	Idle,
	Walk,
	Arrested,
	/** Face down on the road, head forward. */
	Lying,
	/** On hands and knees, pushing up off the ground. */
	PushingUp,
	Kneel,
	WashFace,
	/**
	 * Sitting: hips at seat height, straight legs swung forward into the footwell, back against the
	 * seat. Used for men riding inside a car, where only the chest and head show above the door line.
	 */
	Seated
};

/**
 * Who a body belongs to. Decides the uniform, cap, badges and props.
 * All roles are fictional characters of the game's city.
 */
UENUM(BlueprintType)
enum class EGTAIndiaDutyRole : uint8
{
	Civilian,
	/** Rambo, the main character: 23, torn shirt, worn trousers. */
	Rambo,
	Inspector,
	Constable,
	Driver
};
