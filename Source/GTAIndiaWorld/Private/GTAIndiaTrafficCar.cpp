// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaTrafficCar.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GTAIndiaTrafficManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float MetresToCentimetres = 100.f;

	/** Road surface top is 15 cm; the chassis floats just above it. */
	constexpr float ChassisCentreZCm = 68.f;

	/** Car paints reuse the character palette so no new materials are needed for traffic. */
	const TCHAR* CarPaintPaths[] = {
		TEXT("/Game/City/Characters/M_KurtaBlue"),
		TEXT("/Game/City/Characters/M_SareeRed"),
		TEXT("/Game/City/Characters/M_KurtaGreen"),
		TEXT("/Game/City/Characters/M_KurtaGrey"),
		TEXT("/Game/City/Characters/M_SareeYellow")
	};

	const TCHAR* TyrePath = TEXT("/Game/City/Characters/M_Hair");
	const TCHAR* GlassPath = TEXT("/Game/City/Materials/M_GlassBlue");
}

AGTAIndiaTrafficCar::AGTAIndiaTrafficCar()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BuildBody();
}

void AGTAIndiaTrafficCar::BuildBody()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cube = CubeAsset.Object;
	if (!Cube)
	{
		return;
	}

	auto AddPart = [this, Cube](const TCHAR* Name, const FVector& Location, const FVector& Scale, bool bCollides, bool bCastShadow)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetStaticMesh(Cube);
		Part->SetupAttachment(SceneRoot);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(bCollides ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Part->SetCollisionResponseToAllChannels(bCollides ? ECR_Block : ECR_Ignore);
		Part->SetCastShadow(bCastShadow);
		Parts.Add(Part);
		return Part;
	};

	// Engine cube is 100 cm, so scale is size in metres.
	UStaticMeshComponent* Chassis = AddPart(TEXT("Chassis"), FVector(0.f, 0.f, ChassisCentreZCm), FVector(4.2f, 1.8f, 0.75f), true, true);
	UStaticMeshComponent* Cabin = AddPart(TEXT("Cabin"), FVector(-15.f, 0.f, ChassisCentreZCm + 48.f), FVector(2.3f, 1.66f, 0.62f), false, true);
	AddPart(TEXT("BumperF"), FVector(205.f, 0.f, ChassisCentreZCm - 12.f), FVector(0.22f, 1.7f, 0.35f), false, true);
	AddPart(TEXT("BumperR"), FVector(-205.f, 0.f, ChassisCentreZCm - 12.f), FVector(0.22f, 1.7f, 0.35f), false, true);

	const FVector WheelPositions[] = {
		FVector(135.f, -86.f, 30.f),
		FVector(135.f, 86.f, 30.f),
		FVector(-135.f, -86.f, 30.f),
		FVector(-135.f, 86.f, 30.f)
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(WheelPositions); ++Index)
	{
		const FString Name = FString::Printf(TEXT("Wheel%d"), Index);
		UStaticMeshComponent* Wheel = AddPart(*Name, WheelPositions[Index], FVector(0.62f, 0.62f, 0.24f), false, true);
		Wheel->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	}

	// Paints are applied per car; keep the parts from shadowing without materials while unconfigured.
	if (Chassis && Cabin)
	{
		Chassis->ComponentTags.Add(TEXT("Paint"));
		Cabin->ComponentTags.Add(TEXT("Glass"));
	}
}

void AGTAIndiaTrafficCar::Configure(AGTAIndiaTrafficManager* InManager, const FGTAIndiaRoadSpan& InSpan, bool bInReverse, int32 ColorIndex, float InSpeedCmS, float InLaneOffsetCm)
{
	Manager = InManager;
	Span = InSpan;
	bReverse = bInReverse;
	bHasSpan = Span.LengthM > 1.f;
	SpeedCmS = FMath::Max(60.f, InSpeedCmS);
	LaneOffsetCm = FMath::Clamp(InLaneOffsetCm, -Span.HalfWidthM * 100.f * 0.72f, Span.HalfWidthM * 100.f * 0.72f);
	DistanceCm = bReverse ? Span.LengthM * MetresToCentimetres : 0.f;

	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, CarPaintPaths[FMath::Clamp(ColorIndex, 0, 4)]);
	UMaterialInterface* Tyre = LoadObject<UMaterialInterface>(nullptr, TyrePath);
	UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr, GlassPath);

	for (UStaticMeshComponent* Part : Parts)
	{
		if (!Part)
		{
			continue;
		}

		if (Part->ComponentHasTag(TEXT("Paint")))
		{
			Part->SetMaterial(0, Paint);
		}
		else if (Part->ComponentHasTag(TEXT("Glass")))
		{
			Part->SetMaterial(0, Glass ? Glass : Paint);
		}
		else
		{
			Part->SetMaterial(0, Tyre);
		}
	}

	PlaceAlongSpan();
}

void AGTAIndiaTrafficCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bHasSpan || SpeedCmS <= 0.f)
	{
		return;
	}

	const float SignedSpeed = bReverse ? -SpeedCmS : SpeedCmS;
	DistanceCm += SignedSpeed * DeltaSeconds;

	const float SpanLengthCm = Span.LengthM * MetresToCentimetres;
	if (DistanceCm < 0.f || DistanceCm > SpanLengthCm)
	{
		if (!AdvanceToNextSpan())
		{
			StopDriving();
		}
		return;
	}

	PlaceAlongSpan();
}

bool AGTAIndiaTrafficCar::AdvanceToNextSpan()
{
	AGTAIndiaTrafficManager* ManagerPtr = Manager.Get();
	if (!ManagerPtr)
	{
		return false;
	}

	FGTAIndiaRoadSpan NextSpan;
	bool bNextReverse = false;
	const FVector2D Heading = Span.DirM * (bReverse ? -1.f : 1.f);
	if (!ManagerPtr->GetNextSpan(GetActorLocation(), Heading, NextSpan, bNextReverse))
	{
		return false;
	}

	Span = NextSpan;
	bReverse = bNextReverse;
	DistanceCm = bNextReverse ? NextSpan.LengthM * MetresToCentimetres : 0.f;
	ManagerPtr->NotifyCarAdvanced();
	return true;
}

void AGTAIndiaTrafficCar::PlaceAlongSpan()
{
	const float SpanLengthCm = Span.LengthM * MetresToCentimetres;
	const float AlongCm = FMath::Clamp(DistanceCm, 0.f, SpanLengthCm);
	const FVector2D AlongM = Span.DirM * ((AlongCm - SpanLengthCm * 0.5f) / MetresToCentimetres);
	const FVector2D Side(-Span.DirM.Y, Span.DirM.X);

	const FVector2D PositionM = Span.CenterM + AlongM + Side * (LaneOffsetCm / MetresToCentimetres);
	const FVector2D Facing = Span.DirM * (bReverse ? -1.f : 1.f);
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));

	SetActorLocation(FVector(PositionM.X * MetresToCentimetres, PositionM.Y * MetresToCentimetres, 15.f), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
}
