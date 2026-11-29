// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GTAIndiaCharacterBase.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/**
 * On-foot player character for the greybox and later missions.
 *
 * Third-person spring arm camera, camera-relative movement, sprint, jump.
 * Input assets are created in C++ (subobjects) so the project has no binary input
 * assets to keep in sync; remapping UI in U12 will read these same actions.
 */
UCLASS()
class GTAINDIACORE_API AGTAIndiaCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AGTAIndiaCharacterBase();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void BeginPlay() override;

protected:
	/** Boom that keeps the camera behind the character. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** Third-person camera at the end of the boom. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	void Move(const FInputActionValue& Value);

	/** Virtual so subclasses can divert look input (e.g. while the weapon wheel is open). */
	virtual void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();

	/** Jump handler: vaults a low obstacle when one is in front, otherwise jumps. */
	void OnJumpStarted();

	/** Looks ahead for an enterable vehicle (IGTAIndiaVehicleEntryInterface) and gets in. */
	void OnInteract();

public:
	/**
	 * True when an obstacle top at ObstacleTopZ can be vaulted from feet at FeetZ.
	 * Pure and world-free so it can be unit tested (GTAIndia.Character.VaultHeightProfile).
	 */
	static bool IsVaultableHeight(float ObstacleTopZ, float FeetZ, float MinHeight, float MaxHeight);

protected:
	/**
	 * Forward probe for a knee-to-chest-height ledge; launches the character over it.
	 * Animation is a placeholder until the animation pass (see docs/ART_NEEDS.md).
	 * @return true when a vault was started (the caller then skips the normal jump).
	 */
	bool TryVault();

private:
	/** Cached from UGTAIndiaMovementSettings so input handlers do not query settings. */
	float WalkSpeed = 320.f;
	float SprintSpeed = 640.f;
	float VaultMinHeight = 40.f;
	float VaultMaxHeight = 130.f;
	float VaultReach = 150.f;
	float VaultForwardSpeed = 520.f;
	float VaultUpSpeed = 520.f;
};
