// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GTAIndiaVehicleEntryInterface.generated.h"

class APawn;

/**
 * Contract for anything the player can get into (cars, bikes, later boats).
 *
 * Lives in Core so the on-foot character and the HUD can offer entry without depending on
 * GTAIndiaVehicles; the dependency direction stays Core <- gameplay modules.
 */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UGTAIndiaVehicleEntryInterface : public UInterface
{
	GENERATED_BODY()
};

class GTAINDIACORE_API IGTAIndiaVehicleEntryInterface
{
	GENERATED_BODY()

public:
	/** True when this vehicle is empty, undamaged enough to drive and accepts this driver. */
	virtual bool CanBeEnteredBy(APawn* Driver) const = 0;

	/** Hands the driver's controller to the vehicle and hides/stows the driver pawn. */
	virtual void EnterVehicle(APawn* Driver) = 0;

	/** Returns the controller to the stored driver and places them next to the vehicle. */
	virtual void ExitVehicle() = 0;

	/** Short line for the HUD prompt, e.g. "Enter hatchback". Empty when not enterable. */
	virtual FString GetEntryPrompt() const = 0;
};
