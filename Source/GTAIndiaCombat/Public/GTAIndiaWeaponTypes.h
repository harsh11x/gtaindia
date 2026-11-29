// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GTAIndiaWeaponTypes.generated.h"

/**
 * One weapon's numbers. Player-facing data lives here rather than in code, so tuning a gun is a
 * one-line change and the HUD, the wheel and the firing code all read the same values.
 *
 * These are invented, generic firearms for a fictional city: no real make, model or calibre.
 */
USTRUCT(BlueprintType)
struct GTAINDIACOMBAT_API FGTAIndiaWeaponDef
{
	GENERATED_BODY()

	/** Full name shown in the HUD and the weapon wheel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FString DisplayName = TEXT("Pistol");

	/** Three-letter tag used by the compact HUD panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FString ShortName = TEXT("PST");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1"))
	int32 MagazineSize = 12;

	/** Rounds carried in reserve, not counting the magazine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 ReserveAmmo = 72;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.0"))
	float DamagePerRound = 24.f;

	/** Shot pellets per trigger pull (shotguns fire several). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1"))
	int32 Pellets = 1;

	/** Sustained rate of fire, rounds per minute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1.0"))
	float RoundsPerMinute = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1.0"))
	float RangeM = 55.f;

	/** Half-angle of the random cone, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.0"))
	float SpreadDegrees = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.1"))
	float ReloadSeconds = 1.6f;

	/** True for weapons that keep firing while the trigger is held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bAutomatic = false;
};
