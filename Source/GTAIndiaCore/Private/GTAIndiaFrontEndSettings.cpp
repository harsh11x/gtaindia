// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaFrontEndSettings.h"

#include "Misc/Paths.h"

UGTAIndiaFrontEndSettings::UGTAIndiaFrontEndSettings()
	: MenuMaps({TEXT("MainMenu")})
	, FirstMissionMap(TEXT("/Game/Maps/ProvingBlock"))
	, ChapterTitle(TEXT("Chapter 1 - The Long Night"))
	, Tagline(TEXT("One city. Three debts. No clean way out."))
{
}

bool UGTAIndiaFrontEndSettings::IsMenuMap(const FString& MapName) const
{
	return ShouldUseFrontEnd(MapName, MenuMaps);
}

bool UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(const FString& MapName, const TArray<FString>& InMenuMaps)
{
	if (MapName.IsEmpty())
	{
		return false;
	}

	const FString ShortName = FPaths::GetBaseFilename(MapName);
	for (const FString& Candidate : InMenuMaps)
	{
		if (Candidate.IsEmpty())
		{
			continue;
		}
		if (ShortName.Equals(FPaths::GetBaseFilename(Candidate), ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}
