// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaPoliceBolero.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * The city police's boxy patrol SUV: an original, unbadged Indian-style utility vehicle.
 *
 * It is a look-alike silhouette only. There is no manufacturer badge, no logo, no lettering, no
 * real force name and no third-party model or texture anywhere on it: every panel is an engine
 * cube or cylinder with one of our flat materials. It reads as a police jeep from the proportions
 * (tall boxy body, upright glass, roof light bar, bull bar, blue side stripe) and nothing else.
 *
 * Kinematic: the opening sequence places it every frame. Doors are hinged panels that swing open,
 * wheels spin from a speed value and the roof bar rotates with two alternating beacons.
 */
UCLASS()
class GTAINDIAWORLD_API AGTAIndiaPoliceBolero : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaPoliceBolero();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Door mask, bit 0 front-left, 1 rear-left, 2 front-right, 3 rear-right.
	 * Doors swing open or shut over about 0.35 s.
	 */
	void SetDoorMask(int32 InMask);

	/** Starts or stops the roof beacon and its two flashing lights. */
	void SetBeaconActive(bool bInActive);

	/** Road speed in cm/s; spins the wheels and nothing else. */
	void SetWheelSpeedCmS(float InSpeedCmS);

	/** Nose dip under braking, degrees (negative lifts the nose). */
	void SetBrakePitch(float InPitchDegrees);

	/** Static size of the body shell, for tests and for placing the cast. */
	static float GetLengthCm();
	static float GetWidthCm();
	static float GetHeightCm();

	/** Where a person stands inside the car, local cm: 0 driver, 1 inspector, 2 constable A, 3 constable B. */
	static FVector GetSeatOffsetCm(int32 SeatIndex);

	/** Material key of the white body, for tests. */
	static FName GetBodyPaintMaterial();

	UPROPERTY(EditAnywhere, Category = "Police SUV")
	bool bStartWithBeaconOn = false;

private:
	USceneComponent* AddPivot(const TCHAR* Name);

	/** Panels, wheels, doors and the light bar, built once on BeginPlay (not in the CDO). */
	bool bBuilt = false;
	void BuildShell();
	void BuildWheels();
	void BuildDoors();
	void BuildLightBar();

	UStaticMeshComponent* AddPart(const TCHAR* Name, USceneComponent* Parent, const FVector& LocationCm,
		const FVector& Scale, FName MaterialKey, const FRotator& Rotation = FRotator::ZeroRotator, bool bShadow = true);

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	/** Holds the whole shell so the body can dip under braking. */
	UPROPERTY()
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> BeaconPivot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RedBeaconLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> BlueBeaconLight;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> DoorPivots;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WheelMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	int32 DoorMask = 0;
	bool bBeaconActive = false;
	float WheelSpeedCmS = 0.f;
	float WheelSpinDegrees = 0.f;
	float TargetBrakePitch = 0.f;
	float BeaconPhase = 0.f;
};
