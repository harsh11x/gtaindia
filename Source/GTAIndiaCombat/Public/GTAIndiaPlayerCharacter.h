// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GTAIndiaCharacterBase.h"
#include "GTAIndiaPlayerCharacter.generated.h"

class UGTAIndiaPlayerStatusComponent;
class UGTAIndiaPrimitiveBodyComponent;
class UInputAction;
struct FInputActionValue;

/**
 * The on-foot player: the base character plus health, armour, wanted level, five weapons and the
 * hold-to-open weapon wheel.
 *
 * Kept in the Combat module so Core stays the shared base and does not depend on gameplay modules;
 * AGTAIndiaGameMode loads this class by path from UGTAIndiaGameplaySettings.
 */
UCLASS()
class GTAINDIACOMBAT_API AGTAIndiaPlayerCharacter : public AGTAIndiaCharacterBase
{
	GENERATED_BODY()

public:
	AGTAIndiaPlayerCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION(BlueprintPure, Category = "Status")
	UGTAIndiaPlayerStatusComponent* GetStatus() const { return Status; }

	/** Rambo's visible body (primitive assembly): posed by cutscenes, walked by ground speed. */
	UFUNCTION(BlueprintPure, Category = "Body")
	UGTAIndiaPrimitiveBodyComponent* GetBody() const { return Body; }

protected:
	/** While the weapon wheel is open, look input aims at a wheel slot instead of the camera. */
	virtual void Look(const FInputActionValue& Value) override;

	void OnFireStarted();
	void OnFireTriggered();
	void OnReloadPressed();
	void OnWheelStarted();
	void OnWheelCompleted();
	void OnCycleWeapon(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Status")
	TObjectPtr<UGTAIndiaPlayerStatusComponent> Status;

	/** The character you actually see in third person, and the body the opening scene throws around. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Body")
	TObjectPtr<UGTAIndiaPrimitiveBodyComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> WeaponWheelAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CycleWeaponAction;

private:
	/** Fastest downward speed seen since leaving the ground, for fall damage. */
	float LastFallSpeed = 0.f;
};
