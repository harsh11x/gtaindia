// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GTAIndiaMenuPlayerController.generated.h"

class SWidget;

/**
 * Player controller for front-end maps: owns the menu widget and keeps the cursor visible.
 * Set by AGTAIndiaGameMode::InitGame when the map is listed in GTAIndiaFrontEndSettings.MenuMaps.
 */
UCLASS()
class GTAINDIACORE_API AGTAIndiaMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AGTAIndiaMenuPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The Slate front end, added to the viewport while this controller exists. */
	TSharedPtr<SWidget> MenuWidget;
};
