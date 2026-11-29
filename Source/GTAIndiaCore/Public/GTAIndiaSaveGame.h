// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GTAIndiaSaveGame.generated.h"

/** Difficulty chosen on the New Game page. Stored with the save so missions can read it later. */
UENUM(BlueprintType)
enum class EGTAIndiaDifficulty : uint8
{
	Easy,
	Normal,
	Hard
};

/**
 * One save slot. Deliberately small: mission progress and player state arrive with U9, but the
 * chapter, map and difficulty already make the Load Game page real rather than decorative.
 */
UCLASS()
class GTAINDIACORE_API UGTAIndiaSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Label shown in the Load Game list, e.g. "Chapter 1 - The Long Night". */
	UPROPERTY()
	FString ChapterTitle;

	/** Level to open when the slot is loaded. */
	UPROPERTY()
	FString MapName;

	UPROPERTY()
	EGTAIndiaDifficulty Difficulty = EGTAIndiaDifficulty::Normal;

	/** UTC save time, used for "Continue" (most recent slot). */
	UPROPERTY()
	FDateTime SavedAtUtc;

	/** Bumped when the save layout changes so old slots can be migrated or ignored. */
	UPROPERTY()
	int32 SaveVersion = 1;
};
