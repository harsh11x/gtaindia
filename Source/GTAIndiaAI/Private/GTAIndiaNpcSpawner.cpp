// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaNpcSpawner.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "GTAIndiaCityGenerator.h"
#include "GTAIndiaNpcCharacter.h"

namespace
{
	constexpr float MetresToCentimetres = 100.f;

	const EGTAIndiaNpcRole VendorRoles[] = {
		EGTAIndiaNpcRole::Dhobi,
		EGTAIndiaNpcRole::Milkman,
		EGTAIndiaNpcRole::NewspaperMan,
		EGTAIndiaNpcRole::ChaiVendor,
		EGTAIndiaNpcRole::VegetableVendor
	};

	/** Everyday pedestrians, weighted by repetition rather than a second table. */
	const EGTAIndiaNpcRole PedestrianRoles[] = {
		EGTAIndiaNpcRole::Man,
		EGTAIndiaNpcRole::Man,
		EGTAIndiaNpcRole::Woman,
		EGTAIndiaNpcRole::Woman,
		EGTAIndiaNpcRole::Child,
		EGTAIndiaNpcRole::Child,
		EGTAIndiaNpcRole::Elder,
		EGTAIndiaNpcRole::Shopper
	};

	template <int32 Count>
	EGTAIndiaNpcRole PickRole(const EGTAIndiaNpcRole (&Options)[Count], FRandomStream& Stream)
	{
		return Options[Stream.RandRange(0, Count - 1)];
	}
}

AGTAIndiaNpcSpawner::AGTAIndiaNpcSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void AGTAIndiaNpcSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (!bSpawnOnBeginPlay || PopulationCount <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	AGTAIndiaCityGenerator* Generator = nullptr;
	for (TActorIterator<AGTAIndiaCityGenerator> It(World); It; ++It)
	{
		Generator = *It;
	}

	if (Generator == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia npc: no AGTAIndiaCityGenerator in this level, no population spawned."));
		return;
	}

	// Footpath anchors are pure data, so the population lands on pavements without a navmesh.
	CachedAnchors = AGTAIndiaCityGenerator::BuildPedestrianAnchors(
		Generator->Districts, Generator->ArterialWidthM, Seed + 991, 12000);
	const TArray<FGTAIndiaPedAnchor>& Anchors = CachedAnchors;

	const FVector Origin = GetActorLocation();
	const float RadiusSq = FMath::Square(SpawnRadiusM * MetresToCentimetres);

	TArray<const FGTAIndiaPedAnchor*> Candidates;
	Candidates.Reserve(Anchors.Num());
	for (const FGTAIndiaPedAnchor& Anchor : Anchors)
	{
		const FVector Location(Anchor.PositionM.X * MetresToCentimetres, Anchor.PositionM.Y * MetresToCentimetres, Anchor.GroundZM * MetresToCentimetres);

		// Keep the player's immediate space clear so nobody spawns inside the camera.
		if (FVector::DistSquared2D(Location, Origin) < FMath::Square(6.f * MetresToCentimetres))
		{
			continue;
		}

		if (FVector::DistSquared2D(Location, Origin) <= RadiusSq)
		{
			Candidates.Add(&Anchor);
		}
	}

	if (Candidates.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia npc: no footpath anchors within %.0f m of the spawner."), SpawnRadiusM);
		return;
	}

	// Deterministic shuffle, so the same seed always picks the same pavements.
	FRandomStream Shuffle(Seed);
	for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapWith = Shuffle.RandRange(0, Index);
		Candidates.Swap(Index, SwapWith);
	}

	int32 Vendors = 0;
	int32 MarketAnchors = 0;
	const int32 Target = FMath::Min(PopulationCount, Candidates.Num());

	// One of each trade is guaranteed near the market before chance takes over, so the dhobi,
	// milkman, newspaper man, chaiwala and sabziwala are always present in the bazaar.
	const EGTAIndiaNpcRole GuaranteedVendors[] = {
		EGTAIndiaNpcRole::Dhobi,
		EGTAIndiaNpcRole::Milkman,
		EGTAIndiaNpcRole::NewspaperMan,
		EGTAIndiaNpcRole::ChaiVendor,
		EGTAIndiaNpcRole::VegetableVendor
	};
	int32 GuaranteedUsed = 0;
	TMap<EGTAIndiaNpcRole, int32> RoleTally;

	for (int32 Index = 0; Index < Target; ++Index)
	{
		const FGTAIndiaPedAnchor* Anchor = Candidates[Index];
		if (Anchor == nullptr)
		{
			continue;
		}

		FRandomStream RoleStream(Seed * 31 + Index * 17);
		const bool bMarket = Anchor->DistrictType == EGTAIndiaDistrictType::Market || Anchor->DistrictType == EGTAIndiaDistrictType::OldCity;
		const float VendorChance = bMarket ? 0.45f : 0.10f;
		if (bMarket)
		{
			++MarketAnchors;
		}

		EGTAIndiaNpcRole Role = EGTAIndiaNpcRole::Man;
		if (bMarket && GuaranteedUsed < UE_ARRAY_COUNT(GuaranteedVendors) && Vendors < MaxVendorCount)
		{
			Role = GuaranteedVendors[GuaranteedUsed];
			++GuaranteedUsed;
			++Vendors;
		}
		else if (Vendors < MaxVendorCount && RoleStream.FRand() < VendorChance)
		{
			Role = PickRole(VendorRoles, RoleStream);
			++Vendors;
		}
		else
		{
			Role = PickRole(PedestrianRoles, RoleStream);
		}

		RoleTally.FindOrAdd(Role) += 1;

		const FVector Location(
			Anchor->PositionM.X * MetresToCentimetres,
			Anchor->PositionM.Y * MetresToCentimetres,
			Anchor->GroundZM * MetresToCentimetres);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Anchor->FacingM.Y, Anchor->FacingM.X));
		const FTransform SpawnTransform(FRotator(0.f, Yaw, 0.f), Location);

		AGTAIndiaNpcCharacter* Npc = World->SpawnActorDeferred<AGTAIndiaNpcCharacter>(
			AGTAIndiaNpcCharacter::StaticClass(), SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Npc == nullptr)
		{
			continue;
		}

		Npc->Configure(Role, Seed + Index * 131, Anchor->FacingM);
		Npc->FinishSpawning(SpawnTransform);
		SpawnedNpcs.Add(Npc);
	}

	FString Tally;
	for (const TPair<EGTAIndiaNpcRole, int32>& Entry : RoleTally)
	{
		Tally += FString::Printf(TEXT("%s:%d "), *NpcRoleName(Entry.Key), Entry.Value);
	}

	UE_LOG(LogTemp, Display,
		TEXT("GTAIndia npc population: %d people (%d vendors) placed from %d footpath anchors within %.0f m of the spawner (%d in market/old-town anchors); roles: %s(seed %d)"),
		SpawnedNpcs.Num(), Vendors, Candidates.Num(), SpawnRadiusM, MarketAnchors, *Tally, Seed);
	UE_LOG(LogTemp, Display, TEXT("GTAIndia npc spawner at (%.0f, %.0f) m; anchors total %d"), Origin.X / MetresToCentimetres, Origin.Y / MetresToCentimetres, Anchors.Num());
}

void AGTAIndiaNpcSpawner::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (!World || !bFollowPlayer || CachedAnchors.Num() == 0)
	{
		return;
	}

	if (World->GetTimeSeconds() < NextStreamTime)
	{
		return;
	}
	NextStreamTime = World->GetTimeSeconds() + FMath::Max(0.5f, StreamIntervalSeconds);

	StreamPopulation();
}

void AGTAIndiaNpcSpawner::StreamPopulation()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	const FVector PlayerLocation = Player->GetActorLocation();
	const float DespawnSq = FMath::Square(DespawnRadiusM * MetresToCentimetres);
	const float StreamSq = FMath::Square(StreamRadiusM * MetresToCentimetres);
	const float MinSpawnSq = FMath::Square(90.f * MetresToCentimetres);

	// Not seeded per frame on purpose: streaming is allowed to be non-deterministic, the initial
	// population is what has to be repeatable.
	FRandomStream Stream(Seed + 100000 + FMath::RoundToInt(GetWorld()->GetTimeSeconds() * 31.f));

	int32 Recycled = 0;
	for (AGTAIndiaNpcCharacter* Npc : SpawnedNpcs)
	{
		if (!Npc || FVector::DistSquared2D(Npc->GetActorLocation(), PlayerLocation) <= DespawnSq)
		{
			continue;
		}

		for (int32 Attempt = 0; Attempt < 24; ++Attempt)
		{
			const FGTAIndiaPedAnchor& Candidate = CachedAnchors[Stream.RandRange(0, CachedAnchors.Num() - 1)];
			const FVector CandidateLocation(
				Candidate.PositionM.X * MetresToCentimetres,
				Candidate.PositionM.Y * MetresToCentimetres,
				Candidate.GroundZM * MetresToCentimetres);

			const float DistanceSq = FVector::DistSquared2D(CandidateLocation, PlayerLocation);
			if (DistanceSq < MinSpawnSq || DistanceSq > StreamSq)
			{
				continue;
			}

			// Do not stack two people on the same metre of pavement.
			bool bOccupied = false;
			for (const AGTAIndiaNpcCharacter* Other : SpawnedNpcs)
			{
				if (Other && Other != Npc &&
					FVector::DistSquared2D(Other->GetActorLocation(), CandidateLocation) < FMath::Square(3.f * MetresToCentimetres))
				{
					bOccupied = true;
					break;
				}
			}

			if (bOccupied)
			{
				continue;
			}

			Npc->MoveToAnchor(CandidateLocation, Candidate.FacingM);
			++Recycled;
			break;
		}
	}

	if (Recycled > 0)
	{
		UE_LOG(LogTemp, Verbose, TEXT("GTAIndia npc stream: recycled %d people near the player"), Recycled);
	}
}
