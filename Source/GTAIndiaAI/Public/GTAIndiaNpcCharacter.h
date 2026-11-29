// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaNpcTypes.h"
#include "GTAIndiaNpcCharacter.generated.h"

class UCapsuleComponent;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * One street character, built from engine primitives with the project's flat-colour materials.
 *
 * There is no skeletal mesh or animation asset in the project yet, so the body is a small hierarchy
 * of cube/cylinder/sphere/cone parts with hip and shoulder pivots. Tick swings those pivots for a
 * readable walk and bobs the body, which is enough at street distance and costs one actor tick.
 *
 * Vendors carry their trade: the dhobi a laundry bundle and ironing board, the milkman a yoke with
 * steel cans, the newspaper man a satchel and papers, the chaiwala a stove and kettle, the sabziwala
 * a cart with crates and produce. All of them are fictional; nothing is modelled on a real person.
 */
UCLASS()
class AGTAIndiaNpcCharacter : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaNpcCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Role, appearance seed and walking direction. Call before FinishSpawning. */
	void Configure(EGTAIndiaNpcRole InRole, int32 InSeed, const FVector2D& InDirection);

	UFUNCTION(BlueprintPure, Category = "NPC")
	EGTAIndiaNpcRole GetRole() const { return NpcRole; }

	UFUNCTION(BlueprintPure, Category = "NPC")
	FString GetRoleName() const { return NpcRoleName(NpcRole); }

	UFUNCTION(BlueprintPure, Category = "NPC")
	float GetHeightScale() const { return Look.HeightScale; }

	/** Teleports the NPC to a pavement anchor and restarts its walk from there (streaming). */
	void MoveToAnchor(const FVector& LocationCm, const FVector2D& FacingM);

	/** Named NpcRole because AActor already has a (network) Role property. */
	UPROPERTY(EditAnywhere, Category = "NPC")
	EGTAIndiaNpcRole NpcRole = EGTAIndiaNpcRole::Man;

	UPROPERTY(EditAnywhere, Category = "NPC")
	int32 VariationSeed = 1;

	UPROPERTY(EditAnywhere, Category = "NPC")
	bool bWalking = true;

	UPROPERTY(EditAnywhere, Category = "NPC")
	float WalkSpeedMs = 1.2f;

	/** How far the NPC walks before turning around and retracing the footpath. */
	UPROPERTY(EditAnywhere, Category = "NPC")
	float WalkRangeM = 24.f;

	UPROPERTY(EditAnywhere, Category = "NPC")
	FVector2D MoveDirection = FVector2D(1.f, 0.f);

private:
	void BuildBody();
	void BuildRoleProps(float Scale);
	void UpdateFacing();

	UStaticMeshComponent* AddPart(const TCHAR* PartName, UStaticMesh* Mesh, FName MaterialKey, USceneComponent* Parent,
		const FVector& LocationCm, const FRotator& Rotation, const FVector& Scale, bool bCastShadow = true);
	USceneComponent* AddPivot(const TCHAR* PivotName, USceneComponent* Parent, const FVector& LocationCm);
	UMaterialInterface* LoadMaterial(FName MaterialKey);

	UPROPERTY()
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY()
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> LeftLegPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> RightLegPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> LeftArmPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> RightArmPivot;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> LoadedMaterials;

	FGTAIndiaNpcLook Look;

	float AnimPhase = 0.f;
	float TravelledM = 0.f;
	bool bBodyBuilt = false;
};
