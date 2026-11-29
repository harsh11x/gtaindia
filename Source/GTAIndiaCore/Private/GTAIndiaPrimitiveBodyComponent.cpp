// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaPrimitiveBodyComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* CharacterMaterialDir = TEXT("/Game/City/Characters");
	const TCHAR* FallbackMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial");

	/** Shared by every body so the same material is loaded once. */
	TMap<FName, TWeakObjectPtr<UMaterialInterface>> MaterialCache;

	/** How fast a pose change is blended in, per second. */
	constexpr float PoseInterpSpeed = 7.f;
}

UGTAIndiaPrimitiveBodyComponent::UGTAIndiaPrimitiveBodyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));

	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	SphereMesh = SphereFinder.Object;
	ConeMesh = ConeFinder.Object;
}

void UGTAIndiaPrimitiveBodyComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!bBodyBuilt)
	{
		BuildBody();
	}
}

void UGTAIndiaPrimitiveBodyComponent::BuildBody()
{
	ResolveDefaults();

	const float S = FMath::Max(HeightScale, 0.4f);
	const bool bPolice = DutyRole == EGTAIndiaDutyRole::Inspector || DutyRole == EGTAIndiaDutyRole::Constable
		|| DutyRole == EGTAIndiaDutyRole::Driver;

	BodyPivot = AddPivot(TEXT("Body"), this, FVector::ZeroVector);

	// --- feet and legs, hung from hip pivots so the swing starts at the joint ---
	AddPart(TEXT("BootL"), CubeMesh, TrimMaterial, BodyPivot, FVector(2.f * S, -10.f * S, 4.f * S), FRotator::ZeroRotator,
		FVector(0.26f * S, 0.11f * S, 0.08f * S), false);
	AddPart(TEXT("BootR"), CubeMesh, TrimMaterial, BodyPivot, FVector(2.f * S, 10.f * S, 4.f * S), FRotator::ZeroRotator,
		FVector(0.26f * S, 0.11f * S, 0.08f * S), false);

	LeftLegPivot = AddPivot(TEXT("LeftHip"), BodyPivot, FVector(0.f, -10.f * S, 78.f * S));
	RightLegPivot = AddPivot(TEXT("RightHip"), BodyPivot, FVector(0.f, 10.f * S, 78.f * S));
	AddPart(TEXT("LegL"), CylinderMesh, TrousersMaterial, LeftLegPivot, FVector(0.f, 0.f, -39.f * S), FRotator::ZeroRotator,
		FVector(0.115f, 0.115f, 0.78f * S), false);
	AddPart(TEXT("LegR"), CylinderMesh, TrousersMaterial, RightLegPivot, FVector(0.f, 0.f, -39.f * S), FRotator::ZeroRotator,
		FVector(0.115f, 0.115f, 0.78f * S), false);

	// --- pelvis and torso ---
	AddPart(TEXT("Pelvis"), CubeMesh, TrousersMaterial, BodyPivot, FVector(0.f, 0.f, 82.f * S), FRotator::ZeroRotator,
		FVector(0.21f * S, 0.31f * S, 0.15f * S), false);
	AddPart(TEXT("Torso"), CubeMesh, ShirtMaterial, BodyPivot, FVector(0.f, 0.f, 104.f * S), FRotator::ZeroRotator,
		FVector(0.215f * S, 0.36f * S, 0.52f * S), true);

	if (bTornClothes)
	{
		// A ripped hem, two hanging strips at the side and a dirt patch on the chest.
		AddPart(TEXT("HemTear"), CubeMesh, ShirtMaterial, BodyPivot, FVector(0.f, 0.f, 79.f * S), FRotator(0.f, 0.f, 6.f),
			FVector(0.16f * S, 0.20f * S, 0.07f * S), false);
		AddPart(TEXT("StripA"), CubeMesh, ShirtMaterial, BodyPivot, FVector(0.f, -10.f * S, 76.f * S), FRotator(0.f, 0.f, 14.f),
			FVector(0.03f * S, 0.05f * S, 0.14f * S), false);
		AddPart(TEXT("StripB"), CubeMesh, ShirtMaterial, BodyPivot, FVector(4.f * S, -12.f * S, 78.f * S), FRotator(0.f, 0.f, -9.f),
			FVector(0.03f * S, 0.04f * S, 0.10f * S), false);
		AddPart(TEXT("ChestStain"), CubeMesh, AccentMaterial, BodyPivot, FVector(11.f * S, 6.f * S, 99.f * S), FRotator::ZeroRotator,
			FVector(0.01f, 0.13f * S, 0.17f * S), false);
		// A scraped left knee, attached to the leg so it swings with it.
		AddPart(TEXT("KneeGraze"), CubeMesh, AccentMaterial, LeftLegPivot, FVector(5.6f * S, 0.f, -30.f * S), FRotator::ZeroRotator,
			FVector(0.02f, 0.10f * S, 0.10f * S), false);
	}

	// --- neck, head and face ---
	AddPart(TEXT("Neck"), CylinderMesh, SkinMaterial, BodyPivot, FVector(0.f, 0.f, 134.f * S), FRotator::ZeroRotator,
		FVector(0.07f, 0.07f, 0.07f * S), false);

	HeadPivot = AddPivot(TEXT("Head"), BodyPivot, FVector(0.f, 0.f, 138.f * S));
	AddPart(TEXT("Skull"), SphereMesh, SkinMaterial, HeadPivot, FVector(0.f, 0.f, 9.f * S), FRotator::ZeroRotator,
		FVector(0.20f * S, 0.21f * S, 0.24f * S), true);
	AddPart(TEXT("Nose"), CubeMesh, SkinMaterial, HeadPivot, FVector(10.f * S, 0.f, 8.f * S), FRotator::ZeroRotator,
		FVector(0.05f * S, 0.04f * S, 0.04f * S), false);
	AddPart(TEXT("EarL"), CubeMesh, SkinMaterial, HeadPivot, FVector(0.f, -10.5f * S, 9.f * S), FRotator::ZeroRotator,
		FVector(0.02f, 0.03f, 0.05f * S), false);
	AddPart(TEXT("EarR"), CubeMesh, SkinMaterial, HeadPivot, FVector(0.f, 10.5f * S, 9.f * S), FRotator::ZeroRotator,
		FVector(0.02f, 0.03f, 0.05f * S), false);
	AddPart(TEXT("Hair"), SphereMesh, HairMaterial, HeadPivot, FVector(-1.5f * S, 0.f, 12.f * S), FRotator::ZeroRotator,
		FVector(0.205f * S, 0.215f * S, 0.20f * S), false);

	if (DutyRole == EGTAIndiaDutyRole::Inspector)
	{
		AddPart(TEXT("Moustache"), CubeMesh, HairMaterial, HeadPivot, FVector(10.5f * S, 0.f, 4.f * S), FRotator::ZeroRotator,
			FVector(0.02f, 0.09f * S, 0.025f * S), false);
	}

	if (bPolice)
	{
		// Peaked cap: band, crown and a short brim over the eyes.
		AddPart(TEXT("CapBand"), CylinderMesh, TrimMaterial, HeadPivot, FVector(0.f, 0.f, 21.f * S), FRotator::ZeroRotator,
			FVector(0.21f * S, 0.22f * S, 0.06f * S), false);
		AddPart(TEXT("CapCrown"), CylinderMesh, TrousersMaterial, HeadPivot, FVector(0.f, 0.f, 25.f * S), FRotator::ZeroRotator,
			FVector(0.22f * S, 0.23f * S, 0.05f * S), false);
		AddPart(TEXT("CapBrim"), CubeMesh, TrimMaterial, HeadPivot, FVector(9.f * S, 0.f, 19.f * S), FRotator::ZeroRotator,
			FVector(0.11f * S, 0.19f * S, 0.015f), false);

		// Belt, shoulder tabs and a chest badge.
		AddPart(TEXT("Belt"), CubeMesh, TrimMaterial, BodyPivot, FVector(0.f, 0.f, 84.f * S), FRotator::ZeroRotator,
			FVector(0.225f * S, 0.375f * S, 0.055f * S), false);
		AddPart(TEXT("EpauletteL"), CubeMesh, TrimMaterial, BodyPivot, FVector(0.f, -19.f * S, 129.f * S), FRotator::ZeroRotator,
			FVector(0.10f * S, 0.09f * S, 0.02f), false);
		AddPart(TEXT("EpauletteR"), CubeMesh, TrimMaterial, BodyPivot, FVector(0.f, 19.f * S, 129.f * S), FRotator::ZeroRotator,
			FVector(0.10f * S, 0.09f * S, 0.02f), false);
		AddPart(TEXT("Badge"), CubeMesh, FName("M_BadgeGold"), BodyPivot, FVector(11.f * S, -8.f * S, 118.f * S), FRotator::ZeroRotator,
			FVector(0.015f, 0.05f * S, 0.06f * S), false);

		if (DutyRole == EGTAIndiaDutyRole::Inspector)
		{
			for (int32 Star = 0; Star < 3; ++Star)
			{
				const FString Name = FString::Printf(TEXT("Star%d"), Star);
				AddPart(*Name, SphereMesh, FName("M_BadgeGold"), BodyPivot,
					FVector(11.f * S, -17.f * S, (124.f - Star * 3.f) * S), FRotator::ZeroRotator, FVector(0.018f, 0.018f, 0.018f), false);
			}
		}
	}

	// --- arms, hung from shoulder pivots ---
	LeftArmPivot = AddPivot(TEXT("LeftShoulder"), BodyPivot, FVector(0.f, -20.f * S, 129.f * S));
	RightArmPivot = AddPivot(TEXT("RightShoulder"), BodyPivot, FVector(0.f, 20.f * S, 129.f * S));

	AddPart(TEXT("ArmL"), CylinderMesh, SkinMaterial, LeftArmPivot, FVector(0.f, 0.f, -27.f * S), FRotator::ZeroRotator,
		FVector(0.085f, 0.085f, 0.52f * S), false);
	AddPart(TEXT("ArmR"), CylinderMesh, SkinMaterial, RightArmPivot, FVector(0.f, 0.f, -27.f * S), FRotator::ZeroRotator,
		FVector(0.085f, 0.085f, 0.52f * S), false);
	AddPart(TEXT("HandL"), SphereMesh, SkinMaterial, LeftArmPivot, FVector(0.f, 0.f, -54.f * S), FRotator::ZeroRotator,
		FVector(0.09f, 0.09f, 0.09f), false);
	AddPart(TEXT("HandR"), SphereMesh, SkinMaterial, RightArmPivot, FVector(0.f, 0.f, -54.f * S), FRotator::ZeroRotator,
		FVector(0.09f, 0.09f, 0.09f), false);

	// Sleeves. Rambo's left sleeve is torn off, leaving a bare shoulder.
	AddPart(TEXT("SleeveR"), CylinderMesh, ShirtMaterial, RightArmPivot, FVector(0.f, 0.f, -20.f * S), FRotator::ZeroRotator,
		FVector(0.10f, 0.10f, 0.30f * S), false);
	if (!bTornClothes)
	{
		AddPart(TEXT("SleeveL"), CylinderMesh, ShirtMaterial, LeftArmPivot, FVector(0.f, 0.f, -20.f * S), FRotator::ZeroRotator,
			FVector(0.10f, 0.10f, 0.30f * S), false);
	}
	else
	{
		AddPart(TEXT("SleeveTorn"), CubeMesh, ShirtMaterial, LeftArmPivot, FVector(0.f, 0.f, -6.f * S), FRotator(0.f, 0.f, 10.f),
			FVector(0.11f, 0.11f, 0.05f * S), false);
		// A graze on the bare forearm.
		AddPart(TEXT("ArmGraze"), CubeMesh, AccentMaterial, RightArmPivot, FVector(5.5f * S, 0.f, -40.f * S), FRotator::ZeroRotator,
			FVector(0.01f, 0.05f, 0.07f), false);
	}

	bBodyBuilt = true;
}

void UGTAIndiaPrimitiveBodyComponent::ResolveDefaults()
{
	FRandomStream Random(VariationSeed * 7919 + 17);

	if (HeightScale <= 0.f)
	{
		HeightScale = 1.f;
	}
	if (DutyRole == EGTAIndiaDutyRole::Rambo)
	{
		HeightScale = 1.0f;
		bTornClothes = true;
	}
	else if (DutyRole != EGTAIndiaDutyRole::Civilian && HeightScale == 1.f)
	{
		HeightScale = Random.FRandRange(1.02f, 1.07f);
	}

	const bool bPolice = DutyRole == EGTAIndiaDutyRole::Inspector || DutyRole == EGTAIndiaDutyRole::Constable
		|| DutyRole == EGTAIndiaDutyRole::Driver;

	if (ShirtMaterial.IsNone())
	{
		ShirtMaterial = DutyRole == EGTAIndiaDutyRole::Rambo ? TEXT("M_ShirtTorn")
			: DutyRole == EGTAIndiaDutyRole::Inspector ? TEXT("M_PoliceWhite")
			: bPolice ? TEXT("M_PoliceKhaki")
			: TEXT("M_KurtaWhite");
	}
	if (TrousersMaterial.IsNone())
	{
		TrousersMaterial = bPolice ? TEXT("M_PoliceNavy") : DutyRole == EGTAIndiaDutyRole::Rambo ? TEXT("M_TrousersWorn") : TEXT("M_Dhoti");
	}
	if (SkinMaterial.IsNone())
	{
		const TCHAR* Skins[] = { TEXT("M_Skin1"), TEXT("M_Skin2"), TEXT("M_Skin3"), TEXT("M_Skin4") };
		SkinMaterial = Skins[Random.RandRange(0, 3)];
	}
	if (HairMaterial.IsNone())
	{
		HairMaterial = TEXT("M_Hair");
	}
	if (AccentMaterial.IsNone())
	{
		AccentMaterial = DutyRole == EGTAIndiaDutyRole::Rambo ? TEXT("M_Bruise")
			: bPolice ? TEXT("M_BadgeGold")
			: TEXT("M_SareeRed");
	}
	if (TrimMaterial.IsNone())
	{
		TrimMaterial = bPolice ? TEXT("M_PoliceTrim") : TEXT("M_Boot");
	}
}

void UGTAIndiaPrimitiveBodyComponent::ConfigureRole(EGTAIndiaDutyRole InRole, int32 InSeed)
{
	DutyRole = InRole;
	VariationSeed = InSeed;

	// Clear the role-derived materials so they are chosen again for the new role.
	ShirtMaterial = NAME_None;
	TrousersMaterial = NAME_None;
	SkinMaterial = NAME_None;
	HairMaterial = NAME_None;
	AccentMaterial = NAME_None;
	TrimMaterial = NAME_None;
	HeightScale = 1.f;
	bTornClothes = InRole == EGTAIndiaDutyRole::Rambo;

	if (bBodyBuilt)
	{
		RebuildBody();
	}
}

void UGTAIndiaPrimitiveBodyComponent::RebuildBody()
{
	for (USceneComponent* Pivot : { BodyPivot.Get(), HeadPivot.Get(), LeftLegPivot.Get(), RightLegPivot.Get(), LeftArmPivot.Get(), RightArmPivot.Get() })
	{
		if (Pivot)
		{
			Pivot->DestroyComponent();
		}
	}

	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->DestroyComponent();
		}
	}

	Parts.Reset();
	BodyPivot = nullptr;
	HeadPivot = nullptr;
	LeftLegPivot = nullptr;
	RightLegPivot = nullptr;
	LeftArmPivot = nullptr;
	RightArmPivot = nullptr;
	bBodyBuilt = false;

	BuildBody();
}

void UGTAIndiaPrimitiveBodyComponent::ForcePose(EGTAIndiaBodyPose InPose)
{
	Pose = InPose;
	bPoseForced = true;
}

void UGTAIndiaPrimitiveBodyComponent::ReleasePose()
{
	bPoseForced = false;
	Pose = LocomotionSpeedCmS > 12.f ? EGTAIndiaBodyPose::Walk : EGTAIndiaBodyPose::Idle;
}

FVector UGTAIndiaPrimitiveBodyComponent::GetHeadWorldLocation() const
{
	if (HeadPivot)
	{
		return HeadPivot->GetComponentLocation() + HeadPivot->GetForwardVector() * 10.f;
	}
	return GetComponentLocation() + GetForwardVector() * 8.f + FVector(0.f, 0.f, 148.f);
}

USceneComponent* UGTAIndiaPrimitiveBodyComponent::AddPivot(const TCHAR* PivotName, USceneComponent* Parent, const FVector& LocationCm)
{
	UObject* Outer = GetOwner();
	if (Outer == nullptr)
	{
		Outer = this;
	}

	const FName UniqueName = MakeUniqueObjectName(Outer, USceneComponent::StaticClass(), FName(PivotName));
	USceneComponent* Pivot = NewObject<USceneComponent>(Outer, UniqueName);
	Pivot->SetupAttachment(Parent != nullptr ? Parent : this);
	Pivot->SetRelativeLocation(LocationCm);
	Pivot->RegisterComponent();
	return Pivot;
}

UStaticMeshComponent* UGTAIndiaPrimitiveBodyComponent::AddPart(const TCHAR* PartName, UStaticMesh* Mesh, FName MaterialKey,
	USceneComponent* Parent, const FVector& LocationCm, const FRotator& Rotation, const FVector& Scale, bool bCastShadow)
{
	if (Mesh == nullptr)
	{
		return nullptr;
	}

	UObject* Outer = GetOwner();
	if (Outer == nullptr)
	{
		Outer = this;
	}

	const FName UniqueName = MakeUniqueObjectName(Outer, UStaticMeshComponent::StaticClass(), FName(PartName));
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Outer, UniqueName);
	Part->SetupAttachment(Parent != nullptr ? Parent : this);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, LoadMaterial(MaterialKey));
	Part->SetRelativeLocation(LocationCm);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(bCastShadow);
	Part->RegisterComponent();

	Parts.Add(Part);
	return Part;
}

UMaterialInterface* UGTAIndiaPrimitiveBodyComponent::LoadMaterial(FName MaterialKey)
{
	if (MaterialKey.IsNone())
	{
		return nullptr;
	}

	if (const TWeakObjectPtr<UMaterialInterface>* Cached = MaterialCache.Find(MaterialKey))
	{
		if (Cached->IsValid())
		{
			return Cached->Get();
		}
	}

	const FString Path = FString::Printf(TEXT("%s/%s.%s"), CharacterMaterialDir, *MaterialKey.ToString(), *MaterialKey.ToString());
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path);
	if (Material == nullptr)
	{
		Material = LoadObject<UMaterialInterface>(nullptr, FallbackMaterialPath);
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia story body: material %s missing; using grey. Run Content/Python/make_story_materials.py."), *Path);
	}

	if (Material != nullptr)
	{
		MaterialCache.Add(MaterialKey, Material);
		LoadedMaterials.Add(Material);
	}
	return Material;
}

void UGTAIndiaPrimitiveBodyComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bBodyBuilt)
	{
		return;
	}

	if (!bPoseForced)
	{
		Pose = LocomotionSpeedCmS > 12.f ? EGTAIndiaBodyPose::Walk : EGTAIndiaBodyPose::Idle;
	}

	ApplyPose(DeltaTime);
}

void UGTAIndiaPrimitiveBodyComponent::ApplyPose(float DeltaSeconds)
{
	if (!BodyPivot)
	{
		return;
	}

	// Walk cycles run faster than a breathing idle.
	AnimPhase += DeltaSeconds * (Pose == EGTAIndiaBodyPose::Walk ? 7.6f : 1.9f);

	const float Breath = FMath::Sin(AnimPhase * 0.85f) * (Pose == EGTAIndiaBodyPose::Lying ? 0.6f : 1.1f);

	FVector BodyLocation(0.f, 0.f, Breath);
	FRotator BodyRotation = FRotator::ZeroRotator;
	float LegLPitch = 0.f;
	float LegRPitch = 0.f;
	float ArmLPitch = 3.f;
	float ArmRPitch = -3.f;
	float ArmLYaw = 0.f;
	float ArmRYaw = 0.f;
	float HeadPitch = 0.f;

	switch (Pose)
	{
	case EGTAIndiaBodyPose::Idle:
		ArmLPitch = 4.f + FMath::Sin(AnimPhase) * 1.5f;
		ArmRPitch = -4.f - FMath::Sin(AnimPhase) * 1.5f;
		break;

	case EGTAIndiaBodyPose::Walk:
	{
		const float Swing = FMath::Sin(AnimPhase) * 26.f;
		LegLPitch = Swing;
		LegRPitch = -Swing;
		ArmLPitch = -Swing * 0.70f;
		ArmRPitch = Swing * 0.70f;
		BodyLocation.Z += FMath::Abs(FMath::Sin(AnimPhase)) * 2.2f;
		break;
	}

	case EGTAIndiaBodyPose::Arrested:
		BodyRotation.Pitch = 14.f;
		ArmLPitch = -46.f;
		ArmRPitch = -46.f;
		ArmLYaw = -20.f;
		ArmRYaw = 20.f;
		HeadPitch = 18.f;
		break;

	case EGTAIndiaBodyPose::Lying:
		// Face down, head towards +X, hips 24 cm off the road.
		BodyLocation = FVector(-76.f, 0.f, 24.f + Breath * 0.5f);
		BodyRotation.Pitch = 84.f;
		LegLPitch = 4.f;
		LegRPitch = -3.f;
		ArmLPitch = 10.f;
		ArmRPitch = 4.f;
		ArmLYaw = -34.f;
		ArmRYaw = 28.f;
		HeadPitch = 10.f;
		break;

	case EGTAIndiaBodyPose::PushingUp:
		BodyLocation = FVector(-34.f, 0.f, 42.f + Breath * 0.6f);
		BodyRotation.Pitch = 38.f;
		LegLPitch = 34.f;
		LegRPitch = 14.f;
		ArmLPitch = -22.f;
		ArmRPitch = -20.f;
		ArmLYaw = -12.f;
		ArmRYaw = 12.f;
		HeadPitch = -26.f;
		break;

	case EGTAIndiaBodyPose::Kneel:
		BodyLocation = FVector(0.f, 0.f, -26.f + Breath * 0.5f);
		BodyRotation.Pitch = 24.f;
		LegLPitch = 78.f;
		LegRPitch = 70.f;
		ArmLPitch = 20.f;
		ArmRPitch = 16.f;
		HeadPitch = -14.f;
		break;

	case EGTAIndiaBodyPose::WashFace:
		BodyLocation = FVector(0.f, 0.f, -26.f + Breath * 0.5f);
		BodyRotation.Pitch = 46.f;
		LegLPitch = 80.f;
		LegRPitch = 72.f;
		ArmLPitch = 62.f + FMath::Sin(AnimPhase * 2.1f) * 6.f;
		ArmRPitch = 60.f + FMath::Cos(AnimPhase * 2.1f) * 6.f;
		ArmLYaw = -20.f;
		ArmRYaw = 20.f;
		HeadPitch = 14.f;
		break;

	case EGTAIndiaBodyPose::Seated:
		// Hips a touch below standing height so the whole figure drops into a seat, straight legs
		// swung forward to the pedals (the legs are inside the body shell, so they never show) and
		// the head lands in the middle of the window band. The cap still clears the roof at the
		// tallest officer height scale.
		BodyLocation = FVector(0.f, 0.f, -2.f + Breath * 0.35f);
		BodyRotation.Pitch = -5.f;
		LegLPitch = -62.f;
		LegRPitch = -55.f;
		ArmLPitch = -40.f + FMath::Sin(AnimPhase) * 1.2f;
		ArmRPitch = -38.f - FMath::Sin(AnimPhase) * 1.2f;
		ArmLYaw = -6.f;
		ArmRYaw = 6.f;
		HeadPitch = 1.f;
		break;

	default:
		break;
	}

	BodyPivot->SetRelativeLocation(FMath::VInterpTo(BodyPivot->GetRelativeLocation(), BodyLocation, DeltaSeconds, PoseInterpSpeed));
	BodyPivot->SetRelativeRotation(FMath::RInterpTo(BodyPivot->GetRelativeRotation(), BodyRotation, DeltaSeconds, PoseInterpSpeed));

	if (LeftLegPivot)
	{
		LeftLegPivot->SetRelativeRotation(FRotator(LegLPitch, 0.f, 0.f));
	}
	if (RightLegPivot)
	{
		RightLegPivot->SetRelativeRotation(FRotator(LegRPitch, 0.f, 0.f));
	}
	if (LeftArmPivot)
	{
		LeftArmPivot->SetRelativeRotation(FRotator(ArmLPitch, ArmLYaw, 0.f));
	}
	if (RightArmPivot)
	{
		RightArmPivot->SetRelativeRotation(FRotator(ArmRPitch, ArmRYaw, 0.f));
	}
	if (HeadPivot)
	{
		HeadPivot->SetRelativeRotation(FRotator(HeadPitch, 0.f, 0.f));
	}
}
