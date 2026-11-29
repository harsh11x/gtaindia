// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaCityGenerator.h"
#include "GTAIndiaTrafficManager.generated.h"

class AGTAIndiaTrafficCar;
class USceneComponent;

/**
 * Keeps a ring of moving cars around the player.
 *
 * Cars are kinematic placeholders that follow the road spans derived from the city plan; each car
 * asks this manager which span to drive next, and cars left far behind are destroyed and replaced
 * near the player. That gives continuous traffic on a 10 km map with a fixed budget of ~36 actors
 * instead of thousands, and without a navmesh or Chaos wheeled vehicles.
 *
 * Traffic is right now decorative: it does not obey signals, avoid other cars or react to the
 * player. Driving it properly is part of the vehicle/traffic milestone (docs/ROADMAP.md U5).
 */
UCLASS()
class GTAINDIAWORLD_API AGTAIndiaTrafficManager : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaTrafficManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Number of cars alive at once. */
	UPROPERTY(EditAnywhere, Category = "Traffic", meta = (ClampMin = "0", ClampMax = "200"))
	int32 CarCount = 36;

	/** Cars are spawned within this radius of the player, metres. */
	UPROPERTY(EditAnywhere, Category = "Traffic", meta = (ClampMin = "120.0"))
	float SpawnRadiusM = 520.f;

	/** Cars further than this are recycled, metres. */
	UPROPERTY(EditAnywhere, Category = "Traffic", meta = (ClampMin = "200.0"))
	float DespawnRadiusM = 900.f;

	UPROPERTY(EditAnywhere, Category = "Traffic", meta = (ClampMin = "100.0"))
	float MinSpeedCmS = 420.f;

	UPROPERTY(EditAnywhere, Category = "Traffic", meta = (ClampMin = "100.0"))
	float MaxSpeedCmS = 980.f;

	UPROPERTY(EditAnywhere, Category = "Traffic")
	int32 Seed = 4242;

	UFUNCTION(BlueprintPure, Category = "Traffic")
	int32 GetCarCount() const { return Cars.Num(); }

	/** Next road span to drive, chosen near FromCm and roughly in the direction of HeadingM. */
	bool GetNextSpan(const FVector& FromCm, const FVector2D& HeadingM, FGTAIndiaRoadSpan& OutSpan, bool& bOutReverse);

	/** Called by a car when it turns onto a new span; proves traffic is actually moving. */
	void NotifyCarAdvanced() { ++CarsThatAdvanced; }

private:
	AGTAIndiaCityGenerator* FindCity();
	APawn* FindPlayer() const;
	void SpawnCarNearPlayer();
	void RecycleFarCars();
	float RandomSpeed();

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TArray<TObjectPtr<AGTAIndiaTrafficCar>> Cars;

	TWeakObjectPtr<AGTAIndiaCityGenerator> City;
	FRandomStream Stream;
	float NextUpdateTime = 0.f;
	bool bReported = false;
	bool bReportedMovement = false;
	int32 CarsThatAdvanced = 0;
	float NextSnapshotTime = 0.f;
};
