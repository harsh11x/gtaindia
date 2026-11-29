// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GTAIndiaGameplaySettings.generated.h"

/**
 * Which gameplay classes a map uses, by path.
 *
 * The game mode lives in GTAIndiaCore and must not depend on gameplay modules, so the player pawn
 * (Combat) and the HUD (UI) are named here as soft paths and loaded at InitGame time. A missing
 * module falls back to the Core base character and the Core canvas HUD instead of failing.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Gameplay"))
class GTAINDIACORE_API UGTAIndiaGameplaySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGTAIndiaGameplaySettings();

	/** Pawn spawned for gameplay maps. Path form: /Script/<Module>.<Class>. */
	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	FString PlayerPawnClassPath;

	/** HUD class for gameplay maps. */
	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	FString HudClassPath;
};
