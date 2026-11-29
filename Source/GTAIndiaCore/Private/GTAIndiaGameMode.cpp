// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaGameMode.h"

#include "GTAIndiaCharacterBase.h"
#include "GTAIndiaFrontEndSettings.h"
#include "GTAIndiaGameplaySettings.h"
#include "GTAIndiaHUD.h"
#include "GTAIndiaMenuPlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

AGTAIndiaGameMode::AGTAIndiaGameMode()
{
	// U1 greybox defaults: our own on-foot character and the placeholder canvas HUD.
	DefaultPawnClass = AGTAIndiaCharacterBase::StaticClass();
	HUDClass = AGTAIndiaHUD::StaticClass();
}

void AGTAIndiaGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (FParse::Param(FCommandLine::Get(), TEXT("AutoShot")))
	{
		GetWorldTimerManager().SetTimer(AutoShotTimer, this, &AGTAIndiaGameMode::TakeAutoScreenshot, 3.f, false);
	}
}

void AGTAIndiaGameMode::TakeAutoScreenshot()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia: -AutoShot has no player controller; no screenshot taken"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: -AutoShot taking a screenshot of the current view"));
	PC->ConsoleCommand(TEXT("HighResShot 1600x900"));
}

void AGTAIndiaGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	const UGTAIndiaFrontEndSettings* FrontEnd = GetDefault<UGTAIndiaFrontEndSettings>();
	if (FrontEnd && FrontEnd->IsMenuMap(MapName))
	{
		// Front-end maps have no pawn and no gameplay HUD: the Slate menu controller takes over.
		PlayerControllerClass = AGTAIndiaMenuPlayerController::StaticClass();
		DefaultPawnClass = nullptr;
		HUDClass = nullptr;
		bStartPlayersAsSpectators = true;
		UE_LOG(LogTemp, Log, TEXT("GTAIndia: '%s' is a front-end map; menu controller active"), *MapName);
	}
	else
	{
		// Gameplay classes live in the gameplay modules; Core only knows their paths.
		const UGTAIndiaGameplaySettings* Gameplay = GetDefault<UGTAIndiaGameplaySettings>();
		if (Gameplay)
		{
			if (UClass* PawnClass = LoadClass<APawn>(nullptr, *Gameplay->PlayerPawnClassPath))
			{
				DefaultPawnClass = PawnClass;
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("GTAIndia: player pawn class '%s' not found; using the base character"),
					*Gameplay->PlayerPawnClassPath);
			}

			if (UClass* GameHudClass = LoadClass<AHUD>(nullptr, *Gameplay->HudClassPath))
			{
				HUDClass = GameHudClass;
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("GTAIndia: HUD class '%s' not found; using the canvas HUD"),
					*Gameplay->HudClassPath);
			}
		}

		UE_LOG(LogTemp, Log, TEXT("GTAIndia: gameplay classes pawn=%s hud=%s"),
			DefaultPawnClass ? *DefaultPawnClass->GetName() : TEXT("none"),
			HUDClass ? *HUDClass->GetName() : TEXT("none"));
	}

	Super::InitGame(MapName, Options, ErrorMessage);
}
