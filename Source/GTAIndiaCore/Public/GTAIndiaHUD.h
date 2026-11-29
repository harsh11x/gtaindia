// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GTAIndiaHUD.generated.h"

/**
 * Minimal placeholder HUD: a centre crosshair, a vehicle entry prompt and one status line.
 *
 * Drawn on the canvas so U1/U2 need no UMG assets. U12 replaces this with a
 * Common UI widget hierarchy (HUD, phone, map) driven by C++ view models.
 */
UCLASS()
class GTAINDIACORE_API AGTAIndiaHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	/** Length of each crosshair tick, pixels. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "1.0"))
	float CrosshairLength = 6.f;

	/** Gap between the screen centre and each tick, pixels. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "0.0"))
	float CrosshairGap = 5.f;

	/** How far the crosshair looks for an enterable vehicle, cm. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "10.0", Units = "cm"))
	float EntryPromptTraceDistance = 320.f;

	/** "[E] Enter hatchback" when the crosshair is on an empty vehicle, else empty. */
	FString GetVehicleEntryPrompt() const;
};
