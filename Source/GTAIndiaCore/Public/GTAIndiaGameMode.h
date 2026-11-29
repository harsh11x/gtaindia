// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GTAIndiaGameMode.generated.h"

struct FTimerHandle;

/**
 * Base game mode for every GTAIndia map.
 * Gameplay-specific setup (player character, HUD, subsystems) is added in U1/U2.
 */
UCLASS()
class GTAINDIACORE_API AGTAIndiaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGTAIndiaGameMode();

	/** Swaps in the front-end controller for maps listed in UGTAIndiaFrontEndSettings::MenuMaps. */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

protected:
	virtual void BeginPlay() override;

private:
	/**
	 * Test hook: with -AutoShot on the command line, takes one 1600x900 screenshot a few seconds
	 * after the level starts into Saved/Screenshots. Used to check menus and HUD without a human.
	 */
	void TakeAutoScreenshot();

	FTimerHandle AutoShotTimer;
};
