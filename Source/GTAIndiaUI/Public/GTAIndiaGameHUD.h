// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GTAIndiaGameHUD.generated.h"

class AGTAIndiaCityGenerator;
class UGTAIndiaCinematicSubsystem;
class UGTAIndiaPlayerStatusComponent;

/**
 * The in-game HUD, drawn on the canvas in one pass: minimap (bottom left) with health and armour
 * bars, wanted stars and the current weapon with its magazine/reserve ammo (top left), the
 * hold-to-open weapon wheel, a crosshair, a shot tracer, the vehicle entry prompt and control hints.
 *
 * Canvas rather than UMG keeps the whole HUD reviewable in git and avoids WidgetBlueprint assets.
 * Every value comes from UGTAIndiaPlayerStatusComponent and the city generator, so nothing here is
 * hard-coded gameplay data. Restyling (Common UI, animations) is U12; layouts and colours will move
 * into a HUD style asset then.
 */
UCLASS()
class GTAINDIAUI_API AGTAIndiaGameHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	/** Minimap edge length and how much ground it shows from the player to its edge. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Minimap", meta = (ClampMin = "80.0"))
	float MinimapSizePx = 236.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Minimap", meta = (ClampMin = "20.0"))
	float MinimapRangeM = 260.f;

	/** Radius of the weapon wheel, pixels. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Wheel", meta = (ClampMin = "60.0"))
	float WheelOuterRadiusPx = 168.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Wheel", meta = (ClampMin = "20.0"))
	float WheelInnerRadiusPx = 74.f;

	/** How far the crosshair looks for an enterable vehicle, cm. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "10.0", Units = "cm"))
	float EntryPromptTraceDistance = 320.f;

private:
	UGTAIndiaPlayerStatusComponent* GetStatus() const;
	AGTAIndiaCityGenerator* GetCity() const;

	void DrawMinimap(const UGTAIndiaPlayerStatusComponent& Status, const AGTAIndiaCityGenerator* City, float ClipX, float ClipY);
	void DrawVitals(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY);
	void DrawWantedAndWeapon(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY);
	void DrawWeaponWheel(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY);
	void DrawCrosshairAndTracer(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY);
	void DrawVehiclePrompt(float ClipX, float ClipY);
	void DrawHintsAndDeath(const UGTAIndiaPlayerStatusComponent& Status, float ClipX, float ClipY);

	/** Letterbox, location card and subtitles, drawn instead of the gameplay HUD during a scene. */
	void DrawCinematic(const UGTAIndiaCinematicSubsystem& Cinematic, float ClipX, float ClipY);

	// Small canvas drawing helpers, so the layout code stays readable.
	void Fill(float X, float Y, float W, float H, const FLinearColor& Color);
	void Stroke(float X, float Y, float W, float H, const FLinearColor& Color, float Thickness = 1.f);
	void Line(const FVector2D& A, const FVector2D& B, const FLinearColor& Color, float Thickness = 1.f);
	void Triangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color);
	void Wedge(const FVector2D& Center, float Inner, float Outer, float StartDeg, float EndDeg, const FLinearColor& Color);
	void Text(const FString& String, float X, float Y, const FLinearColor& Color, bool bSmall = true, bool bCentre = false, float Scale = 1.f);
	void Star(const FVector2D& Center, float Radius, const FLinearColor& Color);
	void Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& FillColor);

	/** Flat white texture for solid fills; GWhiteTexture is not exported from the engine in 5.8. */
	const class FTexture* WhiteTexture() const;

	FString GetVehicleEntryPrompt() const;
};
