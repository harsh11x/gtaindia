// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GTAIndiaSaveGame.h"
#include "GTAIndiaSaveSubsystem.generated.h"

/**
 * Save slot management for the front end.
 *
 * Three named slots on disk ("GTAIndia_Slot1..3"). This is the only place that touches save
 * files, so mission progress can grow into it later without changing the UI.
 */
UCLASS()
class GTAINDIACORE_API UGTAIndiaSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 3;

	/** Stable on-disk slot name for a 0-based index; out-of-range indices clamp. */
	static FString MakeSlotName(int32 SlotIndex);

	bool DoesSlotExist(int32 SlotIndex) const;
	UGTAIndiaSaveGame* LoadSlot(int32 SlotIndex) const;

	bool WriteSlot(int32 SlotIndex, const FString& MapName, const FString& ChapterTitle, EGTAIndiaDifficulty Difficulty);
	bool DeleteSlot(int32 SlotIndex);

	/** Index of the newest non-empty slot, or INDEX_NONE. Backs the Continue button. */
	int32 FindMostRecentSlot() const;

	/** First slot with no save, or INDEX_NONE when all three are in use. */
	int32 FindFirstEmptySlot() const;

	/** "Chapter 1 - The Long Night\nHard - 29 Nov 2026, 18:40" or "Empty slot". */
	FText GetSlotSummary(int32 SlotIndex) const;

	static FText DescribeDifficulty(EGTAIndiaDifficulty Difficulty);
};
