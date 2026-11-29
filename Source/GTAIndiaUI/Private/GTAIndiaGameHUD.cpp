// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaGameHUD.h"

#include "CanvasItem.h"
#include "CollisionQueryParams.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TextureResource.h"
#include "EngineUtils.h"
#include "GTAIndiaCinematicSubsystem.h"
#include "GTAIndiaCityGenerator.h"
#include "GTAIndiaGameUserSettings.h"
#include "GTAIndiaPlayerStatusComponent.h"
#include "GTAIndiaVehicleEntryInterface.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor ColorText(0.96f, 0.95f, 0.92f, 1.f);
	const FLinearColor ColorMuted(0.62f, 0.66f, 0.72f, 0.9f);
	const FLinearColor ColorAccent(0.96f, 0.66f, 0.25f, 1.f);
	const FLinearColor ColorHealth(0.85f, 0.28f, 0.22f, 1.f);
	const FLinearColor ColorHealthHigh(0.95f, 0.72f, 0.25f, 1.f);
	const FLinearColor ColorArmour(0.35f, 0.62f, 0.88f, 1.f);
	const FLinearColor ColorPanel(0.02f, 0.03f, 0.045f, 0.78f);
	const FLinearColor ColorPanelStrong(0.03f, 0.045f, 0.06f, 0.92f);
	const FLinearColor ColorSea(0.025f, 0.055f, 0.085f, 0.94f);

	FLinearColor DistrictTint(EGTAIndiaDistrictType Type)
	{
		switch (Type)
		{
		case EGTAIndiaDistrictType::HighRise: return FLinearColor(0.42f, 0.46f, 0.55f, 0.34f);
		case EGTAIndiaDistrictType::MidRise: return FLinearColor(0.38f, 0.41f, 0.46f, 0.30f);
		case EGTAIndiaDistrictType::OldCity: return FLinearColor(0.52f, 0.42f, 0.30f, 0.34f);
		case EGTAIndiaDistrictType::Market: return FLinearColor(0.58f, 0.48f, 0.22f, 0.36f);
		case EGTAIndiaDistrictType::Slum: return FLinearColor(0.42f, 0.35f, 0.28f, 0.30f);
		case EGTAIndiaDistrictType::Industrial: return FLinearColor(0.32f, 0.34f, 0.36f, 0.32f);
		case EGTAIndiaDistrictType::Park: return FLinearColor(0.24f, 0.40f, 0.24f, 0.32f);
		default: return FLinearColor(0.4f, 0.4f, 0.4f, 0.3f);
		}
	}
}

// ----------------------------------------------------------------------- layout

void AGTAIndiaGameHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float ClipX = Canvas->ClipX;
	const float ClipY = Canvas->ClipY;

	// A cutscene owns the screen: bars, a location card and subtitles, nothing else.
	if (const UGTAIndiaCinematicSubsystem* Cinematic = UGTAIndiaCinematicSubsystem::Get(GetWorld()))
	{
		if (Cinematic->IsCinematicActive())
		{
			DrawCinematic(*Cinematic, ClipX, ClipY);
			return;
		}
	}

	const UGTAIndiaPlayerStatusComponent* Status = GetStatus();
	if (!Status)
	{
		return;
	}
	const AGTAIndiaCityGenerator* City = GetCity();

	DrawMinimap(*Status, City, ClipX, ClipY);
	DrawVitals(*Status, ClipX, ClipY);
	DrawWantedAndWeapon(*Status, ClipX, ClipY);
	DrawCrosshairAndTracer(*Status, ClipX, ClipY);
	DrawVehiclePrompt(ClipX, ClipY);
	DrawHintsAndDeath(*Status, ClipX, ClipY);
	DrawWeaponWheel(*Status, ClipX, ClipY);
}

UGTAIndiaPlayerStatusComponent* AGTAIndiaGameHUD::GetStatus() const
{
	const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	return Pawn ? Pawn->FindComponentByClass<UGTAIndiaPlayerStatusComponent>() : nullptr;
}

AGTAIndiaCityGenerator* AGTAIndiaGameHUD::GetCity() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AGTAIndiaCityGenerator* Found = nullptr;
	for (TActorIterator<AGTAIndiaCityGenerator> It(World); It; ++It)
	{
		if (Found == nullptr)
		{
			Found = *It;
		}
	}
	return Found;
}

// ----------------------------------------------------------------------- minimap

void AGTAIndiaGameHUD::DrawMinimap(const UGTAIndiaPlayerStatusComponent& Status, const AGTAIndiaCityGenerator* City, float ClipX, float ClipY)
{
	const float Pad = 26.f;
	const float Size = MinimapSizePx;
	const float OriginX = Pad;
	const float OriginY = ClipY - Pad - Size;
	const FVector2D Centre(OriginX + Size * 0.5f, OriginY + Size * 0.5f);

	Fill(OriginX, OriginY, Size, Size, ColorSea);

	const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}

	const FVector2D PlayerM(Pawn->GetActorLocation().X / 100.f, Pawn->GetActorLocation().Y / 100.f);
	const float Scale = (Size * 0.5f) / FMath::Max(1.f, MinimapRangeM);

	auto ToMap = [&](const FVector2D& WorldM) -> FVector2D
	{
		// North (world +X) is up the map, east (+Y) to the right.
		return FVector2D(
			Centre.X + (WorldM.Y - PlayerM.Y) * Scale,
			Centre.Y - (WorldM.X - PlayerM.X) * Scale);
	};

	auto Clamped = [&](const FVector2D& P) -> FVector2D
	{
		return FVector2D(
			FMath::Clamp(P.X, OriginX + 2.f, OriginX + Size - 2.f),
			FMath::Clamp(P.Y, OriginY + 2.f, OriginY + Size - 2.f));
	};

	if (City)
	{
		// District blocks first, so the map reads as a city and not a scatter of lines.
		for (const FGTAIndiaDistrictDef& District : City->Districts)
		{
			const FVector2D A = ToMap(FVector2D(District.MinM.X, District.MinM.Y));
			const FVector2D B = ToMap(FVector2D(District.MaxM.X, District.MaxM.Y));
			const float X0 = FMath::Max(FMath::Min(A.X, B.X), OriginX + 2.f);
			const float X1 = FMath::Min(FMath::Max(A.X, B.X), OriginX + Size - 2.f);
			const float Y0 = FMath::Max(FMath::Min(A.Y, B.Y), OriginY + 2.f);
			const float Y1 = FMath::Min(FMath::Max(A.Y, B.Y), OriginY + Size - 2.f);
			if (X1 > X0 && Y1 > Y0)
			{
				Fill(X0, Y0, X1 - X0, Y1 - Y0, DistrictTint(District.Type));
			}
		}

		// Roads from the finished plan. Only spans near the player are worth drawing.
		const TArray<FGTAIndiaRoadSpan>& Spans = City->GetRoadSpans();
		const float RangeCm = MinimapRangeM * 100.f;
		for (const FGTAIndiaRoadSpan& Span : Spans)
		{
			const FVector2D Delta = Span.CenterM - PlayerM;
			if (Delta.SizeSquared() > FMath::Square(MinimapRangeM + Span.LengthM))
			{
				continue;
			}
			if (FMath::Abs(Delta.X) * 100.f > RangeCm + Span.LengthM * 100.f || FMath::Abs(Delta.Y) * 100.f > RangeCm)
			{
				continue;
			}
			Line(Clamped(ToMap(Span.StartM())), Clamped(ToMap(Span.EndM())), FLinearColor(0.62f, 0.64f, 0.67f, 0.65f), 1.2f);
		}
	}

	// Player arrow: world yaw -> map direction (east right, north up).
	const float YawRad = FMath::DegreesToRadians(Pawn->GetActorRotation().Yaw);
	const FVector2D Forward(FMath::Sin(YawRad), -FMath::Cos(YawRad));
	const FVector2D Right(Forward.Y, -Forward.X);
	const FVector2D Tip = Centre + Forward * 9.f;
	const FVector2D Left = Centre - Forward * 6.f - Right * 6.f;
	const FVector2D RightPoint = Centre - Forward * 6.f + Right * 6.f;
	Triangle(Tip, Left, RightPoint, ColorAccent);

	Stroke(OriginX, OriginY, Size, Size, FLinearColor(0.85f, 0.66f, 0.32f, 0.55f), 2.f);
	Text(TEXT("N"), Centre.X, OriginY + 4.f, FLinearColor(0.85f, 0.86f, 0.88f, 0.8f), true, true);

	if (City)
	{
		if (const FGTAIndiaDistrictDef* District = AGTAIndiaCityGenerator::FindDistrictAt(City->Districts, PlayerM))
		{
			Text(District->Name.ToUpper(), OriginX + 10.f, OriginY + Size - 20.f, ColorText, true, false);
		}
	}

	// Wanted stars sit just above the minimap, so the corner reads as one cluster with the bars.
	const int32 Wanted = Status.GetWantedLevel();
	if (Wanted > 0)
	{
		for (int32 Index = 0; Index < Wanted; ++Index)
		{
			Star(FVector2D(OriginX + 12.f + Index * 22.f, OriginY - 16.f), 8.f, ColorAccent);
		}
	}
}

// ----------------------------------------------------------------------- vitals

void AGTAIndiaGameHUD::DrawVitals(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY)
{
	const float Pad = 26.f;
	const float X = Pad + MinimapSizePx + 18.f;
	const float Width = FMath::Min(248.f, ClipX * 0.22f);
	const float Bottom = ClipY - Pad;

	// Armour above health, both labelled, both colour-coded.
	const float ArmourY = Bottom - 46.f;
	const float HealthY = Bottom - 22.f;

	Text(FString::Printf(TEXT("ARMOUR   %d"), FMath::RoundToInt(Status.GetArmour())), X, ArmourY - 16.f, ColorMuted, true);
	Bar(X, ArmourY, Width, 9.f, Status.GetArmourFraction(), ColorArmour);

	Text(FString::Printf(TEXT("HEALTH   %d"), FMath::RoundToInt(Status.GetHealth())), X, HealthY - 16.f, ColorMuted, true);
	const FLinearColor HealthColor = FMath::Lerp(ColorHealth, ColorHealthHigh, Status.GetHealthFraction());
	Bar(X, HealthY, Width, 13.f, Status.GetHealthFraction(), HealthColor);
}

// ----------------------------------------------------------------------- wanted + weapon

void AGTAIndiaGameHUD::DrawWantedAndWeapon(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY)
{
	const float Pad = 26.f;

	// Wanted: five stars, filled up to the current level.
	Text(TEXT("WANTED"), Pad, Pad, ColorMuted, true);
	const int32 Wanted = Status.GetWantedLevel();
	for (int32 Index = 0; Index < UGTAIndiaPlayerStatusComponent::MaxWantedLevel; ++Index)
	{
		const bool bFilled = Index < Wanted;
		Star(FVector2D(Pad + 9.f + Index * 24.f, Pad + 32.f), 9.f,
			bFilled ? ColorAccent : FLinearColor(0.30f, 0.32f, 0.35f, 0.75f));
	}

	// Weapon panel: name, tag, and magazine / reserve.
	const float PanelX = Pad;
	const float PanelY = Pad + 52.f;
	const float PanelW = 262.f;
	const float PanelH = 78.f;

	Fill(PanelX, PanelY, PanelW, PanelH, ColorPanelStrong);
	Fill(PanelX, PanelY, 3.f, PanelH, ColorAccent);

	Text(Status.GetWeaponName(Status.GetCurrentWeaponIndex()).ToUpper(), PanelX + 14.f, PanelY + 10.f, ColorText, false, false, 1.05f);
	Text(Status.GetWeaponShortName(Status.GetCurrentWeaponIndex()), PanelX + 14.f, PanelY + 46.f, ColorMuted, true);

	const FString Mag = FString::FromInt(Status.GetAmmoInMagazine());
	const FString Reserve = FString::Printf(TEXT("/ %d"), Status.GetReserveAmmo());
	Text(Mag, PanelX + PanelW - 14.f, PanelY + 6.f, Status.GetAmmoInMagazine() > 0 ? ColorText : ColorHealth, false, true, 1.9f);
	Text(Reserve, PanelX + PanelW - 14.f, PanelY + 50.f, ColorMuted, true, true);

	if (Status.IsReloading())
	{
		Bar(PanelX + 14.f, PanelY + PanelH - 10.f, PanelW - 28.f, 4.f, Status.GetReloadFraction(), ColorAccent);
		Text(TEXT("RELOADING"), PanelX + 14.f, PanelY + PanelH - 26.f, ColorAccent, true);
	}
	else if (Status.GetAmmoInMagazine() == 0 && Status.GetReserveAmmo() > 0)
	{
		Text(TEXT("PRESS R TO RELOAD"), PanelX + 14.f, PanelY + PanelH - 26.f, ColorHealth, true);
	}

	if (Status.IsDead())
	{
		Text(TEXT("DOWN"), PanelX + PanelW - 14.f, PanelY + PanelH - 26.f, ColorHealth, true, true);
	}
}

// ----------------------------------------------------------------------- wheel

void AGTAIndiaGameHUD::DrawWeaponWheel(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY)
{
	if (!Status.IsWheelOpen())
	{
		return;
	}

	// Dim the world so the wheel is the only thing to read.
	Fill(0.f, 0.f, ClipX, ClipY, FLinearColor(0.015f, 0.02f, 0.03f, 0.55f));

	const FVector2D Centre(ClipX * 0.5f, ClipY * 0.5f);
	const int32 Slots = FMath::Max(1, Status.GetWeaponCount());
	const float Sector = 360.f / static_cast<float>(Slots);
	const int32 Selected = Status.GetWheelSelection();

	Text(TEXT("WEAPON WHEEL"), Centre.X, Centre.Y - WheelOuterRadiusPx - 34.f, ColorMuted, true, true, 1.2f);

	for (int32 Index = 0; Index < Slots; ++Index)
	{
		const float Start = -90.f + Index * Sector;
		const float End = Start + Sector;
		const bool bSelected = Index == Selected;

		Wedge(Centre, WheelInnerRadiusPx, WheelOuterRadiusPx, Start, End,
			bSelected ? FLinearColor(0.96f, 0.66f, 0.25f, 0.55f) : FLinearColor(0.06f, 0.08f, 0.10f, 0.85f));

		// Sector outline.
		const float StartRad = FMath::DegreesToRadians(Start);
		const float EndRad = FMath::DegreesToRadians(End);
		const FVector2D OuterStart = Centre + FVector2D(FMath::Cos(StartRad), FMath::Sin(StartRad)) * WheelOuterRadiusPx;
		const FVector2D OuterEnd = Centre + FVector2D(FMath::Cos(EndRad), FMath::Sin(EndRad)) * WheelOuterRadiusPx;
		Line(Centre + FVector2D(FMath::Cos(StartRad), FMath::Sin(StartRad)) * WheelInnerRadiusPx, OuterStart,
			FLinearColor(0.85f, 0.66f, 0.32f, 0.45f), 1.f);
		Line(OuterStart, OuterEnd, FLinearColor(0.85f, 0.66f, 0.32f, 0.45f), 1.f);

		const float MidRad = FMath::DegreesToRadians(Start + Sector * 0.5f);
		const FVector2D LabelPos = Centre + FVector2D(FMath::Cos(MidRad), FMath::Sin(MidRad)) * ((WheelInnerRadiusPx + WheelOuterRadiusPx) * 0.5f);

		const bool bHasAmmo = Index == Status.GetCurrentWeaponIndex();
		Text(Status.GetWeaponShortName(Index), LabelPos.X, LabelPos.Y - 16.f,
			bSelected ? FLinearColor(0.05f, 0.06f, 0.07f, 1.f) : ColorText, false, true, 1.25f);

		const FString AmmoText = bHasAmmo
			? FString::Printf(TEXT("%d / %d"), Status.GetAmmoInMagazine(), Status.GetReserveAmmo())
			: FString();
		if (!AmmoText.IsEmpty())
		{
			Text(AmmoText, LabelPos.X, LabelPos.Y + 6.f,
				bSelected ? FLinearColor(0.10f, 0.11f, 0.12f, 1.f) : ColorMuted, true, true);
		}
	}

	// Hub: the highlighted weapon's name.
	Fill(Centre.X - WheelInnerRadiusPx * 0.82f, Centre.Y - WheelInnerRadiusPx * 0.82f,
		WheelInnerRadiusPx * 1.64f, WheelInnerRadiusPx * 1.64f, ColorPanelStrong);
	Text(Status.GetWeaponName(Selected), Centre.X, Centre.Y - 8.f, ColorText, false, true, 0.95f);
	Text(TEXT("RELEASE TAB TO EQUIP"), Centre.X, Centre.Y + WheelOuterRadiusPx + 18.f, ColorMuted, true, true);
}

// ----------------------------------------------------------------------- crosshair, tracer

void AGTAIndiaGameHUD::DrawCrosshairAndTracer(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY)
{
	if (Status.IsWheelOpen() || Status.IsDead())
	{
		return;
	}

	FVector ShotStart;
	FVector ShotEnd;
	float ShotAge = 0.f;
	if (Status.GetLastShot(ShotStart, ShotEnd, ShotAge))
	{
		const FVector A = Project(ShotStart);
		const FVector B = Project(ShotEnd);
		if (!A.IsZero() && !B.IsZero())
		{
			Line(FVector2D(A.X, A.Y), FVector2D(B.X, B.Y), FLinearColor(1.f, 0.92f, 0.55f, 0.85f - ShotAge * 8.f), 1.6f);
		}
	}

	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	if (Settings && !Settings->bShowCrosshair)
	{
		return;
	}

	const float CentreX = ClipX * 0.5f;
	const float CentreY = ClipY * 0.5f;
	const float Gap = 6.f + (Status.IsReloading() ? 6.f : 0.f);
	const float Length = 7.f;
	const FLinearColor Color(1.f, 1.f, 1.f, 0.62f);

	Line(FVector2D(CentreX - Gap - Length, CentreY), FVector2D(CentreX - Gap, CentreY), Color, 1.4f);
	Line(FVector2D(CentreX + Gap, CentreY), FVector2D(CentreX + Gap + Length, CentreY), Color, 1.4f);
	Line(FVector2D(CentreX, CentreY - Gap - Length), FVector2D(CentreX, CentreY - Gap), Color, 1.4f);
	Line(FVector2D(CentreX, CentreY + Gap), FVector2D(CentreX, CentreY + Gap + Length), Color, 1.4f);
}

// ----------------------------------------------------------------------- prompts

void AGTAIndiaGameHUD::DrawVehiclePrompt(float ClipX, float ClipY)
{
	const FString Prompt = GetVehicleEntryPrompt();
	if (Prompt.IsEmpty())
	{
		return;
	}

	const float Width = 260.f;
	const float Height = 34.f;
	const float X = (ClipX - Width) * 0.5f;
	const float Y = ClipY * 0.5f + 54.f;
	Fill(X, Y, Width, Height, ColorPanel);
	Stroke(X, Y, Width, Height, FLinearColor(0.85f, 0.66f, 0.32f, 0.5f), 1.f);
	Text(Prompt, ClipX * 0.5f, Y + 9.f, ColorText, true, true, 1.05f);
}

void AGTAIndiaGameHUD::DrawCinematic(const UGTAIndiaCinematicSubsystem& Cinematic, float ClipX, float ClipY)
{
	const float Bar = ClipY * 0.11f * Cinematic.GetLetterboxAlpha();
	if (Bar > 0.5f)
	{
		Fill(0.f, 0.f, ClipX, Bar, FLinearColor(0.004f, 0.005f, 0.007f, 1.f));
		Fill(0.f, ClipY - Bar, ClipX, Bar, FLinearColor(0.004f, 0.005f, 0.007f, 1.f));
	}

	// Location card: the city and the time, then a rule and a line of context.
	const float TitleAlpha = Cinematic.GetTitleCardAlpha();
	if (TitleAlpha > 0.01f)
	{
		const FString Title = Cinematic.GetTitleCard().ToString();
		const FString Subtitle = Cinematic.GetTitleCardSubtitle().ToString();
		const float TitleY = ClipY * 0.30f;

		if (!Title.IsEmpty())
		{
			Text(Title, ClipX * 0.5f, TitleY, FLinearColor(0.97f, 0.95f, 0.90f, TitleAlpha), false, true, 2.1f);
			Fill(ClipX * 0.5f - 62.f, TitleY + 60.f, 124.f, 2.f,
				FLinearColor(0.86f, 0.64f, 0.28f, TitleAlpha * 0.9f));
		}
		if (!Subtitle.IsEmpty())
		{
			Text(Subtitle, ClipX * 0.5f, TitleY + 70.f, FLinearColor(0.78f, 0.78f, 0.75f, TitleAlpha), true, true, 1.05f);
		}
	}

	// Subtitles sit just above the lower bar, speaker in amber, line in white, gloss underneath.
	const FString Line = Cinematic.GetSubtitleLine().ToString();
	if (!Line.IsEmpty())
	{
		const FString Speaker = Cinematic.GetSubtitleSpeaker().ToString();
		const FString Gloss = Cinematic.GetSubtitleTranslation().ToString();
		const float PanelWidth = FMath::Min(ClipX * 0.62f, 960.f);
		const float PanelX = (ClipX - PanelWidth) * 0.5f;
		const float PanelHeight = Gloss.IsEmpty() ? 62.f : 86.f;
		const float PanelY = ClipY - Bar - PanelHeight - 22.f;

		Fill(PanelX, PanelY, PanelWidth, PanelHeight, FLinearColor(0.f, 0.f, 0.f, 0.42f));
		if (!Speaker.IsEmpty())
		{
			Text(Speaker, ClipX * 0.5f, PanelY + 7.f, FLinearColor(0.88f, 0.68f, 0.32f, 1.f), true, true);
		}
		Text(Line, ClipX * 0.5f, PanelY + 25.f, ColorText, false, true, 1.18f);
		if (!Gloss.IsEmpty())
		{
			Text(Gloss, ClipX * 0.5f, PanelY + 55.f, FLinearColor(0.72f, 0.74f, 0.78f, 0.95f), true, true);
		}
	}
}

void AGTAIndiaGameHUD::DrawHintsAndDeath(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY)
{
	if (const UGTAIndiaCinematicSubsystem* Cinematic = UGTAIndiaCinematicSubsystem::Get(GetWorld()))
	{
		const FString Objective = Cinematic->GetObjective().ToString();
		if (!Objective.IsEmpty())
		{
			Text(FString::Printf(TEXT("OBJECTIVE   %s"), *Objective), ClipX - 24.f, ClipY - 50.f, ColorAccent, true, true, 1.0f);
		}
	}

	Text(TEXT("TAB hold  weapon wheel     R  reload     LMB  fire     E  enter / exit vehicle"),
		ClipX - 24.f, ClipY - 24.f, FLinearColor(0.62f, 0.66f, 0.72f, 0.55f), true, true);

	if (Status.IsDead())
	{
		Fill(0.f, 0.f, ClipX, ClipY, FLinearColor(0.35f, 0.03f, 0.02f, 0.35f));
		Text(TEXT("YOU ARE DOWN"), ClipX * 0.5f, ClipY * 0.5f - 24.f, ColorText, false, true, 2.2f);
		Text(TEXT("The city has no respawn yet - restart the level to try again."), ClipX * 0.5f, ClipY * 0.5f + 24.f,
			FLinearColor(0.96f, 0.95f, 0.92f, 0.8f), true, true);
	}
}

FString AGTAIndiaGameHUD::GetVehicleEntryPrompt() const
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

// ----------------------------------------------------------------------- primitives

const FTexture* AGTAIndiaGameHUD::WhiteTexture() const
{
	if (Canvas && Canvas->DefaultTexture)
	{
		return Canvas->DefaultTexture->GetResource();
	}
	return (GEngine && GEngine->DefaultTexture) ? GEngine->DefaultTexture->GetResource() : nullptr;
}

void AGTAIndiaGameHUD::Fill(float X, float Y, float W, float H, const FLinearColor& Color)
{
	const FTexture* White = WhiteTexture();
	if (!Canvas || !White || W <= 0.f || H <= 0.f)
	{
		return;
	}
	FCanvasTileItem Tile(FVector2D(X, Y), White, FVector2D(W, H), Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void AGTAIndiaGameHUD::Stroke(float X, float Y, float W, float H, const FLinearColor& Color, float Thickness)
{
	Line(FVector2D(X, Y), FVector2D(X + W, Y), Color, Thickness);
	Line(FVector2D(X + W, Y), FVector2D(X + W, Y + H), Color, Thickness);
	Line(FVector2D(X + W, Y + H), FVector2D(X, Y + H), Color, Thickness);
	Line(FVector2D(X, Y + H), FVector2D(X, Y), Color, Thickness);
}

void AGTAIndiaGameHUD::Line(const FVector2D& A, const FVector2D& B, const FLinearColor& Color, float Thickness)
{
	if (!Canvas)
	{
		return;
	}
	FCanvasLineItem Item(A, B);
	Item.SetColor(Color);
	Item.LineThickness = Thickness;
	Canvas->DrawItem(Item);
}

void AGTAIndiaGameHUD::Triangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}
	const FTexture* White = WhiteTexture();
	if (!White)
	{
		return;
	}
	FCanvasTriangleItem Item(A, B, C, White);
	Item.SetColor(Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AGTAIndiaGameHUD::Wedge(const FVector2D& Center, float Inner, float Outer, float StartDeg, float EndDeg, const FLinearColor& Color)
{
	const int32 Steps = 8;
	float PrevOuterAngle = StartDeg;
	float PrevInnerAngle = StartDeg;

	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		const float Angle = FMath::Lerp(StartDeg, EndDeg, static_cast<float>(Step) / Steps);
		const float PrevOuterRad = FMath::DegreesToRadians(PrevOuterAngle);
		const float PrevInnerRad = FMath::DegreesToRadians(PrevInnerAngle);
		const float OuterRad = FMath::DegreesToRadians(Angle);
		const float InnerRad = FMath::DegreesToRadians(Angle);

		const FVector2D O0 = Center + FVector2D(FMath::Cos(PrevOuterRad), FMath::Sin(PrevOuterRad)) * Outer;
		const FVector2D O1 = Center + FVector2D(FMath::Cos(OuterRad), FMath::Sin(OuterRad)) * Outer;
		const FVector2D I0 = Center + FVector2D(FMath::Cos(PrevInnerRad), FMath::Sin(PrevInnerRad)) * Inner;
		const FVector2D I1 = Center + FVector2D(FMath::Cos(InnerRad), FMath::Sin(InnerRad)) * Inner;

		Triangle(O0, O1, I1, Color);
		Triangle(O0, I1, I0, Color);

		PrevOuterAngle = Angle;
		PrevInnerAngle = Angle;
	}
}

void AGTAIndiaGameHUD::Text(const FString& String, float X, float Y, const FLinearColor& Color, bool bSmall, bool bCentre, float Scale)
{
	if (!Canvas || !GEngine || String.IsEmpty())
	{
		return;
	}

	UFont* Font = bSmall ? GEngine->GetSmallFont() : GEngine->GetMediumFont();
	if (!Font)
	{
		return;
	}

	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(String), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Item.bCentreX = bCentre;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f));
	Canvas->DrawItem(Item);
}

void AGTAIndiaGameHUD::Star(const FVector2D& Center, float Radius, const FLinearColor& Color)
{
	const float Inner = Radius * 0.45f;
	for (int32 Point = 0; Point < 5; ++Point)
	{
		const float OuterAngle = FMath::DegreesToRadians(-90.f + Point * 72.f);
		const float InnerAngle = OuterAngle + FMath::DegreesToRadians(36.f);
		const FVector2D OuterPoint = Center + FVector2D(FMath::Cos(OuterAngle), FMath::Sin(OuterAngle)) * Radius;
		const FVector2D InnerPoint = Center + FVector2D(FMath::Cos(InnerAngle), FMath::Sin(InnerAngle)) * Inner;
		const float NextOuterAngle = FMath::DegreesToRadians(-90.f + (Point + 1) * 72.f);
		const FVector2D NextOuterPoint = Center + FVector2D(FMath::Cos(NextOuterAngle), FMath::Sin(NextOuterAngle)) * Radius;

		Triangle(Center, OuterPoint, InnerPoint, Color);
		Triangle(Center, InnerPoint, NextOuterPoint, Color);
	}
}

void AGTAIndiaGameHUD::Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& FillColor)
{
	Fill(X, Y, W, H, FLinearColor(0.02f, 0.03f, 0.04f, 0.8f));
	Fill(X, Y, W * FMath::Clamp(Fraction, 0.f, 1.f), H, FillColor);
	Stroke(X, Y, W, H, FLinearColor(0.16f, 0.18f, 0.21f, 0.9f), 1.f);
}
