// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GTAIndiaBranding.generated.h"

/**
 * Single source of truth for the shipped game title.
 *
 * "GTAIndia" is a working codename only. The player-facing name lives in
 * Config/GameBranding.ini (section [/Script/GTAIndiaCore.GTAIndiaBrandingSettings])
 * so the game can be renamed without touching code. scripts/rename_project.sh edits it.
 */
UCLASS(Config = GameBranding, DefaultConfig, meta = (DisplayName = "Game Branding"))
class GTAINDIACORE_API UGTAIndiaBrandingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGTAIndiaBrandingSettings();

	/** Player-facing product title (window caption, menus, packaging metadata). */
	UPROPERTY(Config, EditAnywhere, Category = "Branding")
	FText GameTitle;

	/** Internal working codename. Never shown to players. */
	UPROPERTY(Config, EditAnywhere, Category = "Branding")
	FString Codename;

	/** Fictional studio credited in the game. */
	UPROPERTY(Config, EditAnywhere, Category = "Branding")
	FString StudioName;

	/** Compile-time fallback so a missing config never produces an empty title. */
	static const FString& DefaultCodename();
};

/** Blueprint access to branding values (UI widgets use this instead of hard-coded strings). */
UCLASS()
class GTAINDIACORE_API UGTAIndiaBrandingLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "GTAIndia|Branding")
	static FText GetGameTitle();

	UFUNCTION(BlueprintPure, Category = "GTAIndia|Branding")
	static FString GetCodename();
};
