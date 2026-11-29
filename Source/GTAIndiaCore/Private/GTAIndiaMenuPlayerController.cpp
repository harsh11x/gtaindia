// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaMenuPlayerController.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GTAIndiaGameUserSettings.h"
#include "UI/GTAIndiaFrontEndWidget.h"

AGTAIndiaMenuPlayerController::AGTAIndiaMenuPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AGTAIndiaMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!GEngine || !GEngine->GameViewport)
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia: no game viewport; the front end cannot be shown"));
		return;
	}

	MenuWidget = SNew(SGTAIndiaFrontEnd).OwningController(this);
	GEngine->GameViewport->AddViewportWidgetContent(MenuWidget.ToSharedRef(), 100);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MenuWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetUserFocus(0, MenuWidget, EFocusCause::SetDirectly);
	}

	const UGTAIndiaGameUserSettings* UserSettings = UGTAIndiaGameUserSettings::Get();
	UE_LOG(LogTemp, Log, TEXT("GTAIndia: front end ready (welcome screen, settings class %s)"),
		UserSettings ? *UserSettings->GetClass()->GetName() : TEXT("MISSING"));
}

void AGTAIndiaMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MenuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	MenuWidget.Reset();

	Super::EndPlay(EndPlayReason);
}
