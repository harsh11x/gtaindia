// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaNpcCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float MetresToCentimetres = 100.f;
	const TCHAR* CharacterMaterialDir = TEXT("/Game/City/Characters");
	const TCHAR* FallbackMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial");

	/** Shared across every NPC so the same material is loaded once. */
	TMap<FName, TWeakObjectPtr<UMaterialInterface>> MaterialCache;
}

AGTAIndiaNpcCharacter::AGTAIndiaNpcCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(30.f, 85.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Capsule->SetRelativeLocation(FVector(0.f, 0.f, 85.f));
	RootComponent = Capsule;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));

	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	SphereMesh = SphereFinder.Object;
	ConeMesh = ConeFinder.Object;
}

void AGTAIndiaNpcCharacter::Configure(EGTAIndiaNpcRole InRole, int32 InSeed, const FVector2D& InDirection)
{
	NpcRole = InRole;
	VariationSeed = InSeed;

	const FVector2D Direction = InDirection.GetSafeNormal();
	MoveDirection = Direction.IsNearlyZero() ? FVector2D(1.f, 0.f) : Direction;

	switch (NpcRole)
	{
	case EGTAIndiaNpcRole::ChaiVendor:
	case EGTAIndiaNpcRole::VegetableVendor:
		bWalking = false;
		break;
	default:
		bWalking = true;
		break;
	}

	WalkSpeedMs = NpcRole == EGTAIndiaNpcRole::Child ? 1.55f : (NpcRole == EGTAIndiaNpcRole::Elder ? 0.8f : 1.15f);
}

void AGTAIndiaNpcCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!bBodyBuilt)
	{
		BuildBody();
	}

	UpdateFacing();
}

void AGTAIndiaNpcCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bBodyBuilt)
	{
		return;
	}

	if (bWalking && WalkSpeedMs > 0.f)
	{
		const FVector Step(MoveDirection.X * WalkSpeedMs * MetresToCentimetres * DeltaSeconds,
			MoveDirection.Y * WalkSpeedMs * MetresToCentimetres * DeltaSeconds, 0.f);
		AddActorWorldOffset(Step, false);

		TravelledM += WalkSpeedMs * DeltaSeconds;
		if (TravelledM >= FMath::Max(WalkRangeM, 4.f))
		{
			MoveDirection = -MoveDirection;
			TravelledM = 0.f;
			UpdateFacing();
		}
	}

	// Simple procedural walk: legs and arms swing from hip/shoulder pivots, body bobs.
	AnimPhase += DeltaSeconds * (bWalking ? 5.2f : 1.3f);
	const float Swing = FMath::Sin(AnimPhase) * (bWalking ? 22.f : 1.2f);
	const float Bob = FMath::Abs(FMath::Sin(AnimPhase)) * (bWalking ? 2.6f : 0.8f);

	if (LeftLegPivot != nullptr)
	{
		LeftLegPivot->SetRelativeRotation(FRotator(Swing, 0.f, 0.f));
	}
	if (RightLegPivot != nullptr)
	{
		RightLegPivot->SetRelativeRotation(FRotator(-Swing, 0.f, 0.f));
	}
	if (LeftArmPivot != nullptr)
	{
		LeftArmPivot->SetRelativeRotation(FRotator(-Swing * 0.65f, 0.f, 0.f));
	}
	if (RightArmPivot != nullptr)
	{
		RightArmPivot->SetRelativeRotation(FRotator(Swing * 0.65f, 0.f, 0.f));
	}
	if (BodyPivot != nullptr)
	{
		BodyPivot->SetRelativeLocation(FVector(0.f, 0.f, Bob));
	}
}

void AGTAIndiaNpcCharacter::MoveToAnchor(const FVector& LocationCm, const FVector2D& FacingM)
{
	MoveDirection = FacingM.GetSafeNormal();
	if (MoveDirection.IsNearlyZero())
	{
		MoveDirection = FVector2D(1.f, 0.f);
	}

	// Restart the walk from the new anchor so nobody half-walks in place after streaming.
	TravelledM = 0.f;
	AnimPhase = 0.f;
	SetActorLocation(LocationCm);
	UpdateFacing();
}

void AGTAIndiaNpcCharacter::UpdateFacing()
{
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(MoveDirection.Y, MoveDirection.X));
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

USceneComponent* AGTAIndiaNpcCharacter::AddPivot(const TCHAR* PivotName, USceneComponent* Parent, const FVector& LocationCm)
{
	USceneComponent* AttachParent = Parent != nullptr ? Parent : RootComponent.Get();
	USceneComponent* Pivot = NewObject<USceneComponent>(this, PivotName);
	Pivot->SetupAttachment(AttachParent);
	Pivot->SetRelativeLocation(LocationCm);
	Pivot->RegisterComponent();
	AddInstanceComponent(Pivot);
	return Pivot;
}

UStaticMeshComponent* AGTAIndiaNpcCharacter::AddPart(const TCHAR* PartName, UStaticMesh* Mesh, FName MaterialKey, USceneComponent* Parent,
	const FVector& LocationCm, const FRotator& Rotation, const FVector& Scale, bool bCastShadow)
{
	if (Mesh == nullptr)
	{
		return nullptr;
	}

	USceneComponent* AttachParent = Parent != nullptr ? Parent : RootComponent.Get();
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, PartName);
	Part->SetupAttachment(AttachParent);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, LoadMaterial(MaterialKey));
	Part->SetRelativeLocation(LocationCm);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(bCastShadow);
	Part->RegisterComponent();
	AddInstanceComponent(Part);
	return Part;
}

UMaterialInterface* AGTAIndiaNpcCharacter::LoadMaterial(FName MaterialKey)
{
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
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia npc: material %s missing; using the default grey. Run Content/Python/make_character_materials.py."), *Path);
	}

	if (Material != nullptr)
	{
		MaterialCache.Add(MaterialKey, Material);
		LoadedMaterials.Add(Material);
	}
	return Material;
}

void AGTAIndiaNpcCharacter::BuildBody()
{
	Look = SampleNpcLook(NpcRole, VariationSeed);
	const float S = FMath::Max(Look.HeightScale, 0.4f);

	BodyPivot = AddPivot(TEXT("Body"), nullptr, FVector::ZeroVector);
	// The body is built with its shoulders on local X (facing local +Y); the actor faces +X like
	// every other actor in the project, so turn the whole body a quarter turn to face forwards.
	BodyPivot->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	// Feet and legs, hung from hip pivots so the swing starts at the joint.
	AddPart(TEXT("FootL"), CubeMesh, Look.LegsMaterial, BodyPivot, FVector(-10.f * S, -2.f * S, 3.5f * S), FRotator::ZeroRotator, FVector(0.09f * S, 0.22f * S, 0.07f * S), false);
	AddPart(TEXT("FootR"), CubeMesh, Look.LegsMaterial, BodyPivot, FVector(10.f * S, -2.f * S, 3.5f * S), FRotator::ZeroRotator, FVector(0.09f * S, 0.22f * S, 0.07f * S), false);

	LeftLegPivot = AddPivot(TEXT("LeftHip"), BodyPivot, FVector(-10.f * S, 0.f, 78.f * S));
	RightLegPivot = AddPivot(TEXT("RightHip"), BodyPivot, FVector(10.f * S, 0.f, 78.f * S));
	AddPart(TEXT("LegL"), CylinderMesh, Look.LegsMaterial, LeftLegPivot, FVector(0.f, 0.f, -39.f * S), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.78f * S), false);
	AddPart(TEXT("LegR"), CylinderMesh, Look.LegsMaterial, RightLegPivot, FVector(0.f, 0.f, -39.f * S), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.78f * S), false);

	// Saree drape over the legs, in the accent colour.
	if (Look.bSaree)
	{
		AddPart(TEXT("Saree"), ConeMesh, Look.AccentMaterial, BodyPivot, FVector(0.f, 0.f, 40.f * S), FRotator::ZeroRotator, FVector(0.46f * S, 0.38f * S, 0.74f * S), true);
	}

	// Torso, neck and head.
	AddPart(TEXT("Torso"), CubeMesh, Look.TorsoMaterial, BodyPivot, FVector(0.f, 0.f, 104.f * S), FRotator::ZeroRotator, FVector(0.34f * S, 0.20f * S, 0.52f * S));
	AddPart(TEXT("Neck"), CylinderMesh, Look.SkinMaterial, BodyPivot, FVector(0.f, 0.f, 133.f * S), FRotator::ZeroRotator, FVector(0.07f, 0.07f, 0.06f * S), false);
	AddPart(TEXT("Head"), SphereMesh, Look.SkinMaterial, BodyPivot, FVector(0.f, 0.f, 146.f * S), FRotator::ZeroRotator, FVector(0.22f * S, 0.21f * S, 0.23f * S));
	AddPart(TEXT("Hair"), SphereMesh, Look.HairMaterial, BodyPivot, FVector(0.f, -1.2f * S, 149.f * S), FRotator::ZeroRotator, FVector(0.235f * S, 0.225f * S, 0.21f * S), false);

	if (Look.bLongHair)
	{
		AddPart(TEXT("Plaital"), CubeMesh, Look.HairMaterial, BodyPivot, FVector(0.f, -10.f * S, 118.f * S), FRotator::ZeroRotator, FVector(0.12f * S, 0.07f * S, 0.32f * S), false);
	}

	if (Look.bMoustache)
	{
		AddPart(TEXT("Moustache"), CubeMesh, Look.HairMaterial, BodyPivot, FVector(0.f, 10.5f * S, 140.f * S), FRotator::ZeroRotator, FVector(0.08f * S, 0.02f * S, 0.015f * S), false);
	}

	if (Look.bHeadwear)
	{
		AddPart(TEXT("Cap"), CylinderMesh, FName("M_CapWhite"), BodyPivot, FVector(0.f, 0.f, 159.f * S), FRotator::ZeroRotator, FVector(0.20f * S, 0.19f * S, 0.07f * S), false);
	}

	if (Look.bSaree)
	{
		AddPart(TEXT("Dupatta"), CubeMesh, Look.AccentMaterial, BodyPivot, FVector(0.f, -12.f * S, 112.f * S), FRotator::ZeroRotator, FVector(0.18f * S, 0.03f * S, 0.44f * S), false);
	}

	// Arms, hung from shoulder pivots, with hands.
	LeftArmPivot = AddPivot(TEXT("LeftShoulder"), BodyPivot, FVector(-19.f * S, 0.f, 128.f * S));
	RightArmPivot = AddPivot(TEXT("RightShoulder"), BodyPivot, FVector(19.f * S, 0.f, 128.f * S));
	AddPart(TEXT("ArmL"), CylinderMesh, Look.TorsoMaterial, LeftArmPivot, FVector(0.f, 0.f, -26.f * S), FRotator::ZeroRotator, FVector(0.085f, 0.085f, 0.52f * S), false);
	AddPart(TEXT("ArmR"), CylinderMesh, Look.TorsoMaterial, RightArmPivot, FVector(0.f, 0.f, -26.f * S), FRotator::ZeroRotator, FVector(0.085f, 0.085f, 0.52f * S), false);
	AddPart(TEXT("HandL"), SphereMesh, Look.SkinMaterial, LeftArmPivot, FVector(0.f, 0.f, -53.f * S), FRotator::ZeroRotator, FVector(0.09f, 0.09f, 0.09f), false);
	AddPart(TEXT("HandR"), SphereMesh, Look.SkinMaterial, RightArmPivot, FVector(0.f, 0.f, -53.f * S), FRotator::ZeroRotator, FVector(0.09f, 0.09f, 0.09f), false);

	BuildRoleProps(S);

	bBodyBuilt = true;
}

void AGTAIndiaNpcCharacter::BuildRoleProps(float S)
{
	switch (NpcRole)
	{
	case EGTAIndiaNpcRole::Dhobi:
		// Ironing board and a bundle of laundry.
		AddPart(TEXT("IronBoard"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(48.f * S, 20.f * S, 72.f * S), FRotator(0.f, 0.f, 8.f), FVector(0.66f * S, 0.30f * S, 0.05f * S), false);
		AddPart(TEXT("Laundry"), CubeMesh, Look.PropMaterial, BodyPivot, FVector(-40.f * S, 22.f * S, 17.f * S), FRotator::ZeroRotator, FVector(0.34f * S, 0.32f * S, 0.34f * S), false);
		break;

	case EGTAIndiaNpcRole::Milkman:
	{
		// Shoulder yoke with a steel can hanging at each end.
		AddPart(TEXT("Yoke"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(0.f, 0.f, 132.f * S), FRotator::ZeroRotator, FVector(1.24f * S, 0.05f * S, 0.05f * S), false);
		AddPart(TEXT("MilkCanL"), CylinderMesh, Look.PropMaterial, BodyPivot, FVector(-48.f * S, 0.f, 34.f * S), FRotator::ZeroRotator, FVector(0.22f * S, 0.22f * S, 0.40f * S), false);
		AddPart(TEXT("MilkCanR"), CylinderMesh, Look.PropMaterial, BodyPivot, FVector(48.f * S, 0.f, 34.f * S), FRotator::ZeroRotator, FVector(0.22f * S, 0.22f * S, 0.40f * S), false);
		break;
	}

	case EGTAIndiaNpcRole::NewspaperMan:
		// Satchel on the back, folded paper held in front.
		AddPart(TEXT("Satchel"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(0.f, -18.f * S, 104.f * S), FRotator::ZeroRotator, FVector(0.28f * S, 0.10f * S, 0.30f * S), false);
		AddPart(TEXT("Papers"), CubeMesh, Look.PropMaterial, BodyPivot, FVector(0.f, 18.f * S, 92.f * S), FRotator::ZeroRotator, FVector(0.24f * S, 0.16f * S, 0.06f * S), false);
		break;

	case EGTAIndiaNpcRole::ChaiVendor:
	{
		// Table with stove, kettle and cups.
		AddPart(TEXT("ChaiTable"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(56.f * S, 26.f * S, 70.f * S), FRotator::ZeroRotator, FVector(0.60f * S, 0.40f * S, 0.05f * S), false);
		AddPart(TEXT("ChaiStove"), CubeMesh, Look.PropMaterial, BodyPivot, FVector(46.f * S, 26.f * S, 80.f * S), FRotator::ZeroRotator, FVector(0.22f * S, 0.20f * S, 0.16f * S), false);
		AddPart(TEXT("Kettle"), CylinderMesh, Look.PropMaterial, BodyPivot, FVector(54.f * S, 30.f * S, 90.f * S), FRotator::ZeroRotator, FVector(0.13f * S, 0.13f * S, 0.12f * S), false);
		for (int32 Cup = 0; Cup < 3; ++Cup)
		{
			const FString Name = FString::Printf(TEXT("Cup%d"), Cup);
			AddPart(*Name, CylinderMesh, FName("M_CapWhite"), BodyPivot, FVector((70.f + Cup * 9.f) * S, 18.f * S, 76.f * S), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.06f), false);
		}
		break;
	}

	case EGTAIndiaNpcRole::VegetableVendor:
	{
		// Wooden cart with two crates of produce.
		AddPart(TEXT("Cart"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(64.f * S, 30.f * S, 48.f * S), FRotator::ZeroRotator, FVector(1.10f * S, 0.70f * S, 0.46f * S), true);
		AddPart(TEXT("CrateA"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(40.f * S, 30.f * S, 80.f * S), FRotator::ZeroRotator, FVector(0.38f * S, 0.30f * S, 0.16f * S), false);
		AddPart(TEXT("CrateB"), CubeMesh, Look.PropMaterial2, BodyPivot, FVector(82.f * S, 30.f * S, 80.f * S), FRotator::ZeroRotator, FVector(0.38f * S, 0.30f * S, 0.16f * S), false);
		for (int32 Produce = 0; Produce < 4; ++Produce)
		{
			const FString Name = FString::Printf(TEXT("Produce%d"), Produce);
			const float OffsetX = (40.f + (Produce % 2) * 12.f) * S;
			const float OffsetY = (26.f + (Produce / 2) * 10.f) * S;
			AddPart(*Name, SphereMesh, Look.PropMaterial, BodyPivot, FVector(OffsetX, OffsetY, 92.f * S), FRotator::ZeroRotator, FVector(0.09f, 0.09f, 0.08f), false);
		}
		break;
	}

	case EGTAIndiaNpcRole::Shopper:
		AddPart(TEXT("Bag"), CubeMesh, Look.AccentMaterial, BodyPivot, FVector(24.f * S, 10.f * S, 70.f * S), FRotator::ZeroRotator, FVector(0.22f * S, 0.10f * S, 0.26f * S), false);
		break;

	case EGTAIndiaNpcRole::Elder:
		AddPart(TEXT("Stick"), CylinderMesh, Look.PropMaterial2, BodyPivot, FVector(27.f * S, 6.f * S, 45.f * S), FRotator(0.f, 0.f, 6.f), FVector(0.03f, 0.03f, 0.90f * S), false);
		break;

	default:
		break;
	}
}
