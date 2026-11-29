// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaSaveSubsystem.h"

#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "GTAIndiaSaveSubsystem"

FString UGTAIndiaSaveSubsystem::MakeSlotName(int32 SlotIndex)
{
	const int32 Clamped = FMath::Clamp(SlotIndex, 0, SlotCount - 1);
	return FString::Printf(TEXT("GTAIndia_Slot%d"), Clamped + 1);
}

bool UGTAIndiaSaveSubsystem::DoesSlotExist(int32 SlotIndex) const
{
	return UGameplayStatics::DoesSaveGameExist(MakeSlotName(SlotIndex), 0);
}

UGTAIndiaSaveGame* UGTAIndiaSaveSubsystem::LoadSlot(int32 SlotIndex) const
{
	if (!DoesSlotExist(SlotIndex))
	{
		return nullptr;
	}

	return Cast<UGTAIndiaSaveGame>(UGameplayStatics::LoadGameFromSlot(MakeSlotName(SlotIndex), 0));
}

bool UGTAIndiaSaveSubsystem::WriteSlot(int32 SlotIndex, const FString& MapName, const FString& ChapterTitle, EGTAIndiaDifficulty Difficulty)
{
	UGTAIndiaSaveGame* Save = Cast<UGTAIndiaSaveGame>(UGameplayStatics::CreateSaveGameObject(UGTAIndiaSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}

	Save->MapName = MapName;
	Save->ChapterTitle = ChapterTitle;
	Save->Difficulty = Difficulty;
	Save->SavedAtUtc = FDateTime::UtcNow();

	return UGameplayStatics::SaveGameToSlot(Save, MakeSlotName(SlotIndex), 0);
}

bool UGTAIndiaSaveSubsystem::DeleteSlot(int32 SlotIndex)
{
	return UGameplayStatics::DeleteGameInSlot(MakeSlotName(SlotIndex), 0);
}

int32 UGTAIndiaSaveSubsystem::FindMostRecentSlot() const
{
	int32 BestSlot = INDEX_NONE;
	FDateTime BestTime = FDateTime::MinValue();

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		const UGTAIndiaSaveGame* Save = LoadSlot(Index);
		if (Save && Save->SavedAtUtc > BestTime)
		{
			BestTime = Save->SavedAtUtc;
			BestSlot = Index;
		}
	}

	return BestSlot;
}

int32 UGTAIndiaSaveSubsystem::FindFirstEmptySlot() const
{
	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		if (!DoesSlotExist(Index))
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

FText UGTAIndiaSaveSubsystem::DescribeDifficulty(EGTAIndiaDifficulty Difficulty)
{
	switch (Difficulty)
	{
	case EGTAIndiaDifficulty::Easy:
		return LOCTEXT("DifficultyEasy", "Easy");
	case EGTAIndiaDifficulty::Hard:
		return LOCTEXT("DifficultyHard", "Hard");
	default:
		return LOCTEXT("DifficultyNormal", "Normal");
	}
}

FText UGTAIndiaSaveSubsystem::GetSlotSummary(int32 SlotIndex) const
{
	const UGTAIndiaSaveGame* Save = LoadSlot(SlotIndex);
	if (!Save)
	{
		return LOCTEXT("EmptySlot", "Empty slot");
	}

	// FDateTime has no local-time conversion in 5.8, so the timestamp is shown as UTC.
	const FString When = Save->SavedAtUtc.ToString(TEXT("%d %b %Y, %H:%M UTC"));
	return FText::FromString(FString::Printf(TEXT("%s\n%s - %s"), *Save->ChapterTitle, *DescribeDifficulty(Save->Difficulty).ToString(), *When));
}

#undef LOCTEXT_NAMESPACE
