// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaHUD.h"

#include "CanvasItem.h"
#include "CollisionQueryParams.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GTAIndiaGameUserSettings.h"
#include "GTAIndiaVehicleEntryInterface.h"

void AGTAIndiaHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const FLinearColor CrosshairColor(1.f, 1.f, 1.f, 0.55f);
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	const bool bShowCrosshair = !Settings || Settings->bShowCrosshair;

	// Four ticks around a small gap: reads clearly on both light and dark ground.
	const FVector2D Ticks[4][2] = {
		{FVector2D(CenterX - CrosshairGap - CrosshairLength, CenterY), FVector2D(CenterX - CrosshairGap, CenterY)},
		{FVector2D(CenterX + CrosshairGap, CenterY), FVector2D(CenterX + CrosshairGap + CrosshairLength, CenterY)},
		{FVector2D(CenterX, CenterY - CrosshairGap - CrosshairLength), FVector2D(CenterX, CenterY - CrosshairGap)},
		{FVector2D(CenterX, CenterY + CrosshairGap), FVector2D(CenterX, CenterY + CrosshairGap + CrosshairLength)},
	};

	if (bShowCrosshair)
	{
		for (const auto& Tick : Ticks)
		{
			FCanvasLineItem Line(Tick[0], Tick[1]);
			Line.SetColor(CrosshairColor);
			Line.LineThickness = 1.5f;
			Canvas->DrawItem(Line);
		}
	}

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	if (!Font)
	{
		return;
	}

	const FString EntryPrompt = GetVehicleEntryPrompt();
	if (!EntryPrompt.IsEmpty())
	{
		FCanvasTextItem Prompt(
			FVector2D(CenterX - 90.f, CenterY + 36.f),
			FText::FromString(EntryPrompt),
			Font,
			FLinearColor(1.f, 0.85f, 0.4f, 1.f));
		Canvas->DrawItem(Prompt);
	}

	FCanvasTextItem Label(
		FVector2D(24.f, 24.f),
		FText::FromString(TEXT("GTAIndia - U2 greybox (WASD move, mouse look, Space jump, Shift sprint, E enter/exit vehicle, Esc pause)")),
		Font,
		FLinearColor::White);
	Canvas->DrawItem(Label);
}

FString AGTAIndiaHUD::GetVehicleEntryPrompt() const
{
	const APlayerController* PlayerController = PlayerOwner;
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!PlayerPawn || !World)
	{
		return FString();
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaHudPrompt), false, PlayerPawn);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + ViewRotation.Vector() * EntryPromptTraceDistance, ECC_Visibility, Params))
	{
		return FString();
	}

	const IGTAIndiaVehicleEntryInterface* Vehicle = Cast<IGTAIndiaVehicleEntryInterface>(Hit.GetActor());
	if (!Vehicle || !Vehicle->CanBeEnteredBy(const_cast<APawn*>(PlayerPawn)))
	{
		return FString();
	}

	return FString::Printf(TEXT("[E] %s"), *Vehicle->GetEntryPrompt());
}
