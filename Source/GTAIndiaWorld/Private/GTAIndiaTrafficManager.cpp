// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaTrafficManager.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GTAIndiaTrafficCar.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr float MetresToCentimetres = 100.f;
}

AGTAIndiaTrafficManager::AGTAIndiaTrafficManager()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void AGTAIndiaTrafficManager::BeginPlay()
{
	Super::BeginPlay();

	Stream.Initialize(Seed);
	City = FindCity();

	// Spawn a first batch immediately so the street is alive when the level starts.
	NextUpdateTime = 0.f;
}

AGTAIndiaCityGenerator* AGTAIndiaTrafficManager::FindCity()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AGTAIndiaCityGenerator* Found = nullptr;
	for (TActorIterator<AGTAIndiaCityGenerator> It(World); It; ++It)
	{
		if (Found == nullptr)
		{
			Found = *It;
		}
	}
	return Found;
}

APawn* AGTAIndiaTrafficManager::FindPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

float AGTAIndiaTrafficManager::RandomSpeed()
{
	return Stream.FRandRange(MinSpeedCmS, MaxSpeedCmS);
}

void AGTAIndiaTrafficManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (World->GetTimeSeconds() < NextUpdateTime)
	{
		return;
	}
	NextUpdateTime = World->GetTimeSeconds() + 1.f;

	if (!City.IsValid())
	{
		City = FindCity();
	}

	if (!City.IsValid() || City->GetRoadSpans().Num() == 0)
	{
		return;
	}

	if (!FindPlayer())
	{
		return;
	}

	RecycleFarCars();

	int32 Spawned = 0;
	while (Cars.Num() < CarCount && Spawned < 6)
	{
		const int32 Before = Cars.Num();
		SpawnCarNearPlayer();
		if (Cars.Num() == Before)
		{
			break; // no suitable road this attempt; try again next second
		}
		++Spawned;
	}

	if (!bReported && Cars.Num() > 0)
	{
		bReported = true;
		UE_LOG(LogTemp, Display, TEXT("GTAIndia traffic: %d cars driving on %d road spans near the player (seed %d)"),
			Cars.Num(), City->GetRoadSpans().Num(), Seed);
	}

	if (!bReportedMovement && CarsThatAdvanced >= 5)
	{
		bReportedMovement = true;
		UE_LOG(LogTemp, Display, TEXT("GTAIndia traffic moving: %d cars on the road, %d span changes so far"),
			Cars.Num(), CarsThatAdvanced);
	}

	// A periodic snapshot: how many cars are alive and where the first one is, so a headless run
	// can prove traffic exists and actually moves.
	if (World->GetTimeSeconds() >= NextSnapshotTime)
	{
		NextSnapshotTime = World->GetTimeSeconds() + 10.f;
		const FVector FirstLocation = Cars.Num() > 0 && Cars[0] ? Cars[0]->GetActorLocation() : FVector::ZeroVector;
		UE_LOG(LogTemp, Display, TEXT("GTAIndia traffic snapshot: %d/%d cars, %d span changes, first car at (%.0f, %.0f) m"),
			Cars.Num(), CarCount, CarsThatAdvanced, FirstLocation.X / MetresToCentimetres, FirstLocation.Y / MetresToCentimetres);
	}
}

void AGTAIndiaTrafficManager::SpawnCarNearPlayer()
{
	UWorld* World = GetWorld();
	APawn* Player = FindPlayer();
	if (!World || !Player || !City.IsValid())
	{
		return;
	}

	const TArray<FGTAIndiaRoadSpan>& Spans = City->GetRoadSpans();
	const FVector PlayerCm = Player->GetActorLocation();
	const FVector2D PlayerM(PlayerCm.X / MetresToCentimetres, PlayerCm.Y / MetresToCentimetres);

	for (int32 Attempt = 0; Attempt < 40; ++Attempt)
	{
		const FGTAIndiaRoadSpan& Candidate = Spans[Stream.RandRange(0, Spans.Num() - 1)];
		if (Candidate.LengthM < 45.f)
		{
			continue;
		}

		const float DistanceSq = FVector2D::DistSquared(Candidate.CenterM, PlayerM);
		if (DistanceSq < FMath::Square(110.f) || DistanceSq > FMath::Square(SpawnRadiusM))
		{
			continue;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.Owner = this;

		AGTAIndiaTrafficCar* Car = World->SpawnActor<AGTAIndiaTrafficCar>(
			AGTAIndiaTrafficCar::StaticClass(), FTransform::Identity, Params);
		if (!Car)
		{
			return;
		}

		// Start at whichever end of the span is nearer the player, otherwise the car appears
		// hundreds of metres away and is recycled before anyone sees it.
		const float DistToStart = FVector2D::DistSquared(Candidate.StartM(), PlayerM);
		const float DistToEnd = FVector2D::DistSquared(Candidate.EndM(), PlayerM);
		const bool bStartAtEnd = DistToEnd < DistToStart;

		// Keep to one side of the centre line, like a lane.
		const float Lane = Candidate.HalfWidthM * MetresToCentimetres * Stream.FRandRange(0.18f, 0.55f) * (Stream.FRand() < 0.5f ? -1.f : 1.f);
		Car->Configure(this, Candidate, bStartAtEnd, Stream.RandRange(0, 4), RandomSpeed(), Lane);

		if (FVector::DistSquared2D(Car->GetActorLocation(), PlayerCm) > FMath::Square(DespawnRadiusM * MetresToCentimetres * 0.95f))
		{
			Car->Destroy();
			continue;
		}

		Cars.Add(Car);
		return;
	}
}

void AGTAIndiaTrafficManager::RecycleFarCars()
{
	APawn* Player = FindPlayer();
	if (!Player)
	{
		return;
	}

	const FVector PlayerCm = Player->GetActorLocation();
	const float DespawnSq = FMath::Square(DespawnRadiusM * MetresToCentimetres);

	for (int32 Index = Cars.Num() - 1; Index >= 0; --Index)
	{
		AGTAIndiaTrafficCar* Car = Cars[Index];
		if (!Car || !Car->IsAliveOnRoad() ||
			FVector::DistSquared2D(Car->GetActorLocation(), PlayerCm) > DespawnSq)
		{
			if (Car)
			{
				Car->StopDriving();
				Car->Destroy();
			}
			Cars.RemoveAt(Index);
		}
	}
}

bool AGTAIndiaTrafficManager::GetNextSpan(const FVector& FromCm, const FVector2D& HeadingM, FGTAIndiaRoadSpan& OutSpan, bool& bOutReverse)
{
	if (!City.IsValid())
	{
		return false;
	}

	const TArray<FGTAIndiaRoadSpan>& Spans = City->GetRoadSpans();
	if (Spans.Num() == 0)
	{
		return false;
	}

	const FVector2D FromM(FromCm.X / MetresToCentimetres, FromCm.Y / MetresToCentimetres);
	TArray<int32, TInlineAllocator<64>> Options;

	for (int32 Index = 0; Index < Spans.Num(); ++Index)
	{
		const FGTAIndiaRoadSpan& Candidate = Spans[Index];
		if (Candidate.LengthM < 45.f)
		{
			continue;
		}

		if (FVector2D::DistSquared(Candidate.CenterM, FromM) > FMath::Square(420.f))
		{
			continue;
		}

		// Only spans that carry on roughly the way we were already heading, so cars do not
		// spin around at the end of every block.
		const FVector2D ToEnd = (Candidate.EndM() - FromM).GetSafeNormal();
		const FVector2D ToStart = (Candidate.StartM() - FromM).GetSafeNormal();
		const float BestDot = FMath::Max(ToEnd | HeadingM, ToStart | HeadingM);
		if (BestDot < 0.15f)
		{
			continue;
		}

		Options.Add(Index);
	}

	if (Options.Num() == 0)
	{
		return false;
	}

	OutSpan = Spans[Options[Stream.RandRange(0, Options.Num() - 1)]];

	// Enter from whichever end is closer, so the car appears to continue instead of jumping.
	const float DistToStart = FVector2D::DistSquared(OutSpan.StartM(), FromM);
	const float DistToEnd = FVector2D::DistSquared(OutSpan.EndM(), FromM);
	bOutReverse = DistToEnd < DistToStart;
	return true;
}
