// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaGameplaySettings.h"

UGTAIndiaGameplaySettings::UGTAIndiaGameplaySettings()
{
	PlayerPawnClassPath = TEXT("/Script/GTAIndiaCombat.GTAIndiaPlayerCharacter");
	HudClassPath = TEXT("/Script/GTAIndiaUI.GTAIndiaGameHUD");
	CategoryName = TEXT("Game");
}
