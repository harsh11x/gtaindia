// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GTAIndiaStoryTypes.h"
#include "GTAIndiaPrimitiveBodyComponent.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * A humanoid built from engine primitives, attachable to any actor or pawn.
 *
 * The project has no skeletal mesh, rig or animation asset (docs/ART_NEEDS.md), so story characters
 * are assembled from cube/cylinder/sphere/cone parts with hip, shoulder and head pivots, exactly
 * like the street crowd. This component adds what a cutscene needs: a set of blendshape-free poses
 * (standing, arrested, face down, pushing up, kneeling, washing) and a uniform per duty role.
 *
 * Local axes match an Unreal actor: +X forward, +Y right, +Z up. The origin is at the feet.
 * Parts never collide, so the body can be posed through the road without pushing anything.
 *
 * Everything is flat colour from /Game/City/Characters; nothing here is a third-party asset.
 */
UCLASS(ClassGroup = (GTAIndia), meta = (BlueprintSpawnableComponent))
class GTAINDIACORE_API UGTAIndiaPrimitiveBodyComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UGTAIndiaPrimitiveBodyComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Sets the role and a look seed; rebuilds immediately when the body already exists. */
	void ConfigureRole(EGTAIndiaDutyRole InRole, int32 InSeed);

	/** Destroys and rebuilds every part. Safe to call repeatedly. */
	void RebuildBody();

	/** Cutscene pose the body holds until ReleasePose(). */
	void ForcePose(EGTAIndiaBodyPose InPose);

	/** Hands the pose back to ground speed (Idle when still, Walk when moving). */
	void ReleasePose();

	/** Ground speed in cm/s, used for Idle/Walk when no pose is forced. */
	void SetLocomotionSpeed(float SpeedCmS) { LocomotionSpeedCmS = SpeedCmS; }

	UFUNCTION(BlueprintPure, Category = "Body")
	EGTAIndiaBodyPose GetPose() const { return Pose; }

	UFUNCTION(BlueprintPure, Category = "Body")
	bool IsBodyBuilt() const { return bBodyBuilt; }

	UFUNCTION(BlueprintPure, Category = "Body")
	float GetHeightScale() const { return HeightScale; }

	/** World position of the mouth, for dialogue props such as a spit or a cigarette. */
	UFUNCTION(BlueprintPure, Category = "Body")
	FVector GetHeadWorldLocation() const;

	UPROPERTY(EditAnywhere, Category = "Body")
	EGTAIndiaDutyRole DutyRole = EGTAIndiaDutyRole::Civilian;

	UPROPERTY(EditAnywhere, Category = "Body")
	int32 VariationSeed = 1;

	UPROPERTY(EditAnywhere, Category = "Body")
	float HeightScale = 1.f;

	/** Ripped sleeve, torn hem and dirt. Used for Rambo. */
	UPROPERTY(EditAnywhere, Category = "Body")
	bool bTornClothes = false;

	/** Empty means "use the role default". */
	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName ShirtMaterial;

	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName TrousersMaterial;

	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName SkinMaterial;

	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName HairMaterial;

	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName AccentMaterial;

	UPROPERTY(EditAnywhere, Category = "Body|Materials")
	FName TrimMaterial;

private:
	void BuildBody();
	void ResolveDefaults();
	void ApplyPose(float DeltaSeconds);

	UStaticMeshComponent* AddPart(const TCHAR* PartName, UStaticMesh* Mesh, FName MaterialKey, USceneComponent* Parent,
		const FVector& LocationCm, const FRotator& Rotation, const FVector& Scale, bool bCastShadow);
	USceneComponent* AddPivot(const TCHAR* PivotName, USceneComponent* Parent, const FVector& LocationCm);
	UMaterialInterface* LoadMaterial(FName MaterialKey);

	UPROPERTY()
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> HeadPivot;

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
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> LoadedMaterials;

	EGTAIndiaBodyPose Pose = EGTAIndiaBodyPose::Idle;
	bool bPoseForced = false;
	float LocomotionSpeedCmS = 0.f;
	float AnimPhase = 0.f;
	bool bBodyBuilt = false;
};
