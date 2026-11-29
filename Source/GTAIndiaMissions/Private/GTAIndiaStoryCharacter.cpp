// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaStoryCharacter.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GTAIndiaPrimitiveBodyComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AGTAIndiaStoryCharacter::AGTAIndiaStoryCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Body = CreateDefaultSubobject<UGTAIndiaPrimitiveBodyComponent>(TEXT("Body"));
	Body->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	SpitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spit"));
	SpitMesh->SetupAttachment(SceneRoot);
	if (SphereFinder.Succeeded())
	{
		SpitMesh->SetStaticMesh(SphereFinder.Object);
	}
	SpitMesh->SetRelativeScale3D(FVector(0.05f, 0.05f, 0.035f));
	SpitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SpitMesh->SetCastShadow(false);
	SpitMesh->SetVisibility(false);

	if (UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/Materials/M_Water")))
	{
		SpitMesh->SetMaterial(0, Water);
	}
}

void AGTAIndiaStoryCharacter::Configure(EGTAIndiaDutyRole InRole, int32 InSeed)
{
	DutyRole = InRole;
	VariationSeed = InSeed;

	if (Body)
	{
		Body->ConfigureRole(DutyRole, VariationSeed);
	}
}

void AGTAIndiaStoryCharacter::BeginPlay()
{
	if (Body)
	{
		Body->ConfigureRole(DutyRole, VariationSeed);
	}

	Super::BeginPlay();

	TargetYaw = GetActorRotation().Yaw;
	UE_LOG(LogTemp, Log, TEXT("GTAIndia story: character role=%d spawned at %s"),
		static_cast<int32>(DutyRole), *GetActorLocation().ToCompactString());
}

void AGTAIndiaStoryCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (DeltaSeconds > 0.f)
	{
		const FRotator Current = GetActorRotation();
		const float NewYaw = FMath::FixedTurn(Current.Yaw, TargetYaw, 260.f * DeltaSeconds);
		SetActorRotation(FRotator(0.f, NewYaw, 0.f));
	}

	if (SpitTime >= 0.f)
	{
		SpitTime += DeltaSeconds;
		const float T = SpitTime;
		const FVector Forward = GetActorForwardVector();
		const FVector Origin(GetActorLocation().X + Forward.X * 12.f, GetActorLocation().Y + Forward.Y * 12.f, SpitStartZ);

		// Simple arc: 120 cm/s forward, 130 cm/s up, gravity 980 cm/s².
		const FVector Position = Origin + Forward * (120.f * T) + FVector(0.f, 0.f, 130.f * T - 490.f * T * T);
		SpitMesh->SetWorldLocation(Position);

		if (T > 1.1f)
		{
			SpitTime = -1.f;
			SpitMesh->SetVisibility(false);
		}
	}
}

void AGTAIndiaStoryCharacter::SetPose(EGTAIndiaBodyPose InPose)
{
	if (Body)
	{
		Body->ForcePose(InPose);
	}
}

void AGTAIndiaStoryCharacter::FaceLocation(const FVector& WorldLocation)
{
	const FVector Delta = WorldLocation - GetActorLocation();
	if (Delta.SizeSquared2D() > 4.f)
	{
		TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
	}
}

void AGTAIndiaStoryCharacter::PlaySpit()
{
	if (!SpitMesh || !Body)
	{
		return;
	}

	SpitStartZ = Body->GetHeadWorldLocation().Z - 4.f;
	SpitMesh->SetWorldLocation(Body->GetHeadWorldLocation());
	SpitMesh->SetVisibility(true);
	SpitTime = 0.f;
}
