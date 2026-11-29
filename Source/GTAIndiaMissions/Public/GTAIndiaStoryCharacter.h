// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaStoryTypes.h"
#include "GTAIndiaStoryCharacter.generated.h"

class UGTAIndiaPrimitiveBodyComponent;
class UStaticMeshComponent;

/**
 * A named character in a story scene: a primitive body, a pose and a facing direction.
 *
 * The opening cutscene spawns four of these (a driver, two constables and one inspector) and
 * drives them by moving the actor and setting poses. Nothing here ticks gameplay logic; it exists so a cutscene
 * can put a readable person on screen without a skeletal mesh or a level sequence asset.
 */
UCLASS()
class GTAINDIAMISSIONS_API AGTAIndiaStoryCharacter : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaStoryCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Role and look seed. Safe before or after BeginPlay. */
	void Configure(EGTAIndiaDutyRole InRole, int32 InSeed);

	void SetPose(EGTAIndiaBodyPose InPose);

	/** Turns smoothly to look at a world point. */
	void FaceLocation(const FVector& WorldLocation);

	/** A small practised spit from the mouth: used by the inspector. */
	void PlaySpit();

	UFUNCTION(BlueprintPure, Category = "Story")
	UGTAIndiaPrimitiveBodyComponent* GetBody() const { return Body; }

	UFUNCTION(BlueprintPure, Category = "Story")
	EGTAIndiaDutyRole GetDutyRole() const { return DutyRole; }

	UPROPERTY(EditAnywhere, Category = "Story")
	EGTAIndiaDutyRole DutyRole = EGTAIndiaDutyRole::Constable;

	UPROPERTY(EditAnywhere, Category = "Story")
	int32 VariationSeed = 1;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UGTAIndiaPrimitiveBodyComponent> Body;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SpitMesh;

	/** Degrees; the actor eases towards it every tick. */
	float TargetYaw = 0.f;

	/** Seconds into the spit arc, or negative when idle. */
	float SpitTime = -1.f;

	float SpitStartZ = 0.f;
};
