// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaCinematicSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

UGTAIndiaCinematicSubsystem* UGTAIndiaCinematicSubsystem::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UGTAIndiaCinematicSubsystem>() : nullptr;
}

void UGTAIndiaCinematicSubsystem::BeginCinematic()
{
	bCinematicActive = true;
}

void UGTAIndiaCinematicSubsystem::EndCinematic()
{
	bCinematicActive = false;
	LetterboxAlpha = 0.f;
	TitleAlpha = 0.f;
	TitleText = FText::GetEmpty();
	TitleSubtitleText = FText::GetEmpty();
	ClearSubtitle();
}

void UGTAIndiaCinematicSubsystem::SetLetterbox(float Alpha)
{
	LetterboxAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
}

void UGTAIndiaCinematicSubsystem::SetTitleCard(const FText& InTitle, const FText& InSubtitle, float Alpha)
{
	TitleText = InTitle;
	TitleSubtitleText = InSubtitle;
	TitleAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
}

void UGTAIndiaCinematicSubsystem::SetSubtitle(const FText& InSpeaker, const FText& InLine, const FText& InTranslation)
{
	SubtitleSpeaker = InSpeaker;
	SubtitleLine = InLine;
	SubtitleTranslation = InTranslation;
}

void UGTAIndiaCinematicSubsystem::ClearSubtitle()
{
	SubtitleSpeaker = FText::GetEmpty();
	SubtitleLine = FText::GetEmpty();
	SubtitleTranslation = FText::GetEmpty();
}

void UGTAIndiaCinematicSubsystem::SetObjective(const FText& InObjective)
{
	ObjectiveText = InObjective;
}

void UGTAIndiaCinematicSubsystem::Reset()
{
	EndCinematic();
	ObjectiveText = FText::GetEmpty();
}
