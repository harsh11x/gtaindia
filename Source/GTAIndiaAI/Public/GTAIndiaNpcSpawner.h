// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaCityGenerator.h"
#include "GTAIndiaNpcSpawner.generated.h"

class USceneComponent;

class AGTAIndiaNpcCharacter;

/**
 * Fills the streets around itself with people.
 *
 * Placement comes from the city generator's footpath anchors, so NPCs stand and walk where the city
 * actually has pavements instead of on roads or in the sea. Role mix depends on the district: the
 * bazaar and old town get a high share of vendors (dhobi, milkman, newspaper man, chaiwala,
 * sabziwala), other districts mostly everyday pedestrians, women, children and elders.
 *
 * Deterministic: same Seed, same population in the same places.
 */
UCLASS()
class AGTAIndiaNpcSpawner : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaNpcSpawner();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Population")
	bool bSpawnOnBeginPlay = true;

	UPROPERTY(EditAnywhere, Category = "Population", meta = (ClampMin = "0", ClampMax = "400"))
	int32 PopulationCount = 48;

	UPROPERTY(EditAnywhere, Category = "Population", meta = (ClampMin = "50.0"))
	float SpawnRadiusM = 500.f;

	/** Floor is the people this spawner has actually created. */
	UPROPERTY(EditAnywhere, Category = "Population", meta = (ClampMin = "0"))
	int32 MaxVendorCount = 14;

	UPROPERTY(EditAnywhere, Category = "Population")
	int32 Seed = 7717;

	/** Keeps the crowd around the player instead of one fixed square of the city. */
	UPROPERTY(EditAnywhere, Category = "Streaming")
	bool bFollowPlayer = true;

	/** People are recycled to new pavements once they are this far from the player, metres. */
	UPROPERTY(EditAnywhere, Category = "Streaming", meta = (ClampMin = "100.0"))
	float DespawnRadiusM = 560.f;

	/** Recycled people are placed within this radius of the player, metres. */
	UPROPERTY(EditAnywhere, Category = "Streaming", meta = (ClampMin = "80.0"))
	float StreamRadiusM = 420.f;

	UPROPERTY(EditAnywhere, Category = "Streaming", meta = (ClampMin = "0.5"))
	float StreamIntervalSeconds = 2.f;

	UFUNCTION(BlueprintPure, Category = "Population")
	int32 GetSpawnedCount() const { return SpawnedNpcs.Num(); }

private:
	/** Needed so the actor's placement in the map survives saving; an actor with no root loses it. */
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TArray<TObjectPtr<AGTAIndiaNpcCharacter>> SpawnedNpcs;

	void StreamPopulation();

	/** Every footpath anchor in the city, kept so recycling needs no regeneration. */
	TArray<FGTAIndiaPedAnchor> CachedAnchors;

	float NextStreamTime = 0.f;
};
