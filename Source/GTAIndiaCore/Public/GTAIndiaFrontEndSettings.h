// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GTAIndiaFrontEndSettings.generated.h"

/**
 * Front-end configuration: which maps show the menu, and where "New Game" starts.
 *
 * Keeping the map names in config means the menu can be reached at any time (it is just a level
 * with the menu game mode), and the first mission moves without touching UI code.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Front End"))
class GTAINDIACORE_API UGTAIndiaFrontEndSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGTAIndiaFrontEndSettings();

	/** Maps whose name matches one of these start the menu instead of gameplay. */
	UPROPERTY(Config, EditAnywhere, Category = "Maps")
	TArray<FString> MenuMaps;

	/** Level started by "New Game". Package path, e.g. /Game/Maps/M01_FirstNight. */
	UPROPERTY(Config, EditAnywhere, Category = "Maps")
	FString FirstMissionMap;

	/** Chapter label shown on the New Game page and stored in the save. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FString ChapterTitle;

	/** One-line pitch under the game title. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FString Tagline;

	/** Case-insensitive match of either the short name ("MainMenu") or package path. */
	bool IsMenuMap(const FString& MapName) const;

	/** Pure helper used by AGTAIndiaGameMode and by automation tests. */
	static bool ShouldUseFrontEnd(const FString& MapName, const TArray<FString>& InMenuMaps);
};
