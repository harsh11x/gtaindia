// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GTAIndiaWeaponTypes.h"
#include "GTAIndiaPlayerStatusComponent.generated.h"

/**
 * Everything the game HUD needs about the player, in one place: health, armour, the wanted level,
 * the five carried weapons, their ammo, the reload timer and the weapon-wheel state.
 *
 * One component rather than three so the HUD reads a single object per frame and the prototype has
 * no cross-component ordering problems. Split weapon handling into its own component when enemies
 * and pickups arrive (see docs/PROJECT_STATE.md).
 *
 * Combat is hitscan: no projectiles, no skeleton, no animation hooks yet.
 */
UCLASS(ClassGroup = (GTAIndia), meta = (BlueprintSpawnableComponent))
class GTAINDIACOMBAT_API UGTAIndiaPlayerStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGTAIndiaPlayerStatusComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---------------------------------------------------------------- vitals

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetMaxHealth() const { return MaxHealth; }

	/** 0..1, for the health bar. */
	UFUNCTION(BlueprintPure, Category = "Status")
	float GetHealthFraction() const { return MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetArmour() const { return Armour; }

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetMaxArmour() const { return MaxArmour; }

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetArmourFraction() const { return MaxArmour > 0.f ? FMath::Clamp(Armour / MaxArmour, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Status")
	bool IsDead() const { return bDead; }

	/** Armour soaks ArmourShare of the hit; the rest comes off health. */
	UFUNCTION(BlueprintCallable, Category = "Status")
	void ApplyDamage(float Amount, AActor* Causer);

	UFUNCTION(BlueprintCallable, Category = "Status")
	void Heal(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Status")
	void RestoreArmour(float Amount);

	// ---------------------------------------------------------------- wanted

	UFUNCTION(BlueprintPure, Category = "Status")
	int32 GetWantedLevel() const { return WantedLevelForHeat(WantedHeat); }

	UFUNCTION(BlueprintPure, Category = "Status")
	int32 GetWantedHeat() const { return WantedHeat; }

	/** Adding heat is the only way up the wanted ladder; it decays when nothing happens. */
	UFUNCTION(BlueprintCallable, Category = "Status")
	void ReportCrime(int32 Heat);

	/** Heat thresholds: 0, 40, 100, 180, 280, 400 -> stars 0..5. */
	static int32 WantedLevelForHeat(int32 Heat);

	static constexpr int32 MaxWantedLevel = 5;

	// ---------------------------------------------------------------- weapons

	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetWeaponCount() const { return Definitions.Num(); }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	FString GetWeaponName(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	FString GetWeaponShortName(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetCurrentWeaponIndex() const { return CurrentWeapon; }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetAmmoInMagazine() const;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetMagazineSize() const;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	bool IsReloading() const { return bReloading; }

	/** 0..1 through the current reload, for the HUD's reload bar. */
	UFUNCTION(BlueprintPure, Category = "Weapons")
	float GetReloadFraction() const;

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void SelectWeapon(int32 Index);

	/** Delta = +1 for the next weapon, -1 for the previous; wraps around. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void CycleWeapon(int32 Delta);

	/** One trigger pull. Returns true when a round actually left the barrel. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	bool TryFire();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void StartReload();

	/** Physics-free helpers, used by the HUD maths and by automation tests. */
	static void ComputeReload(int32 InMagazine, int32 Reserve, int32 MagazineSize, int32& OutMagazine, int32& OutReserve);
	static void ComputeDamageSplit(float InHealth, float InArmour, float Damage, float ArmourShare, float& OutHealth, float& OutArmour);

	// ---------------------------------------------------------------- weapon wheel

	UFUNCTION(BlueprintPure, Category = "Wheel")
	bool IsWheelOpen() const { return bWheelOpen; }

	UFUNCTION(BlueprintPure, Category = "Wheel")
	int32 GetWheelSelection() const { return WheelSelection; }

	UFUNCTION(BlueprintCallable, Category = "Wheel")
	void OpenWheel();

	/** Mouse/stick movement while the wheel is open is aimed at a slot instead of the camera. */
	UFUNCTION(BlueprintCallable, Category = "Wheel")
	void AddWheelAim(const FVector2D& AimDelta);

	/** Closes the wheel and equips the highlighted slot. */
	UFUNCTION(BlueprintCallable, Category = "Wheel")
	void CloseWheelAndSelect();

	/** Closes the wheel without changing weapon (e.g. the player pressed Escape). */
	UFUNCTION(BlueprintCallable, Category = "Wheel")
	void CancelWheel();

	/** Slot nearest to an aim vector: slot 0 is up, slots run clockwise. */
	static int32 WheelSlotForAim(const FVector2D& Aim, int32 SlotCount);

	// ---------------------------------------------------------------- HUD helpers

	/** Last shot's trace, valid for a fraction of a second; used to draw a tracer. */
	UFUNCTION(BlueprintPure, Category = "HUD")
	bool GetLastShot(FVector& OutStart, FVector& OutEnd, float& OutAgeSeconds) const;

private:
	void FinishReload();
	void FireOneShot(const FGTAIndiaWeaponDef& Def, const FVector& ViewLocation, const FRotator& ViewRotation);
	const FGTAIndiaWeaponDef& CurrentDefinition() const;

	UPROPERTY(EditAnywhere, Category = "Vitals")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, Category = "Vitals")
	float MaxArmour = 100.f;

	UPROPERTY(EditAnywhere, Category = "Vitals")
	float ArmourShare = 0.7f;

	UPROPERTY(EditAnywhere, Category = "Wanted")
	int32 HeatPerCrime = 8;

	/** Heat lost per second once nothing has happened for CrimeCooldownSeconds. */
	UPROPERTY(EditAnywhere, Category = "Wanted")
	float HeatDecayPerSecond = 4.f;

	UPROPERTY(EditAnywhere, Category = "Wanted")
	float CrimeCooldownSeconds = 14.f;

	float Health = 100.f;
	float Armour = 50.f;
	bool bDead = false;

	int32 WantedHeat = 0;
	float TimeSinceCrime = 1000.f;

	UPROPERTY()
	TArray<FGTAIndiaWeaponDef> Definitions;

	TArray<int32> Magazines;
	TArray<int32> Reserves;

	int32 CurrentWeapon = 0;
	bool bReloading = false;
	float ReloadStartTime = 0.f;
	float ReloadEndTime = 0.f;
	float NextFireTime = 0.f;

	bool bWheelOpen = false;
	int32 WheelSelection = 0;
	FVector2D WheelAim = FVector2D::ZeroVector;

	FVector LastShotStart = FVector::ZeroVector;
	FVector LastShotEnd = FVector::ZeroVector;
	float LastShotTime = -100.f;
};
