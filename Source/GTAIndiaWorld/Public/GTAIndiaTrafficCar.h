// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaCityGenerator.h"
#include "GTAIndiaTrafficCar.generated.h"

class AGTAIndiaTrafficManager;
class USceneComponent;
class UStaticMeshComponent;

/**
 * One moving car in the street traffic. Kinematic: it follows its road span at a fixed speed and
 * asks the manager for the next span at the end. No Chaos physics, no skeletal mesh, no damage -
 * a placeholder body made of a chassis, a cabin and four wheels.
 *
 * It blocks the player (so you can bump into traffic) but traffic does not avoid traffic or the
 * player yet; that belongs to the vehicle/AI pass (docs/PROJECT_STATE.md).
 */
UCLASS()
class GTAINDIAWORLD_API AGTAIndiaTrafficCar : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaTrafficCar();

	virtual void Tick(float DeltaSeconds) override;

	/** Puts the car on the span, at one end, with a random colour index 0..4. */
	void Configure(AGTAIndiaTrafficManager* InManager, const FGTAIndiaRoadSpan& InSpan, bool bInReverse, int32 ColorIndex, float InSpeedCmS, float InLaneOffsetCm);

	/** True while the car is still on a sane span (the manager recycles it otherwise). */
	bool IsAliveOnRoad() const { return bHasSpan; }

	/** Called by the manager when the car leaves the streaming radius. */
	void StopDriving() { bHasSpan = false; SetActorTickEnabled(false); }

private:
	void BuildBody();
	void PlaceAlongSpan();
	bool AdvanceToNextSpan();

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	TWeakObjectPtr<AGTAIndiaTrafficManager> Manager;

	FGTAIndiaRoadSpan Span;
	bool bReverse = false;
	bool bHasSpan = false;
	float SpeedCmS = 700.f;
	float LaneOffsetCm = 0.f;

	/** Distance travelled from the span's start end, cm. */
	float DistanceCm = 0.f;
};
