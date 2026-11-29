// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaOpeningSequence.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GTAIndiaCinematicSubsystem.h"
#include "GTAIndiaPlayerCharacter.h"
#include "GTAIndiaPoliceBolero.h"
#include "GTAIndiaPrimitiveBodyComponent.h"
#include "GTAIndiaStoryCharacter.h"
#include "GTAIndiaTrafficManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Beat times, seconds from the start. These are the only numbers the direction reads. */
	constexpr float ArrivalEnd = 6.5f;
	constexpr float DoorsOpen = 6.5f;
	constexpr float DragStart = 7.6f;
	constexpr float DragHold = 9.0f;
	constexpr float ThrowStart = 10.0f;
	constexpr float DragEnd = 12.6f;
	constexpr float InsultStart = 12.6f;
	constexpr float InsultEnd = 19.4f;
	constexpr float DepartureStart = 20.6f;
	constexpr float RecoveryStart = 26.f;
	constexpr float WashStart = 34.f;
	constexpr float End = 38.f;

	/** The inspector spits here; the voice, the animation and the sound all read this beat. */
	constexpr float SpitBeat = 15.2f;

	/**
	 * The mix. These are cue-sheet numbers, not gameplay tuning: how loud the beds sit under the
	 * dialogue and how far the car is before its engine and siren have gone.
	 */
	constexpr float SirenVolume = 0.55f;
	constexpr float EngineVolume = 0.5f;
	constexpr float SoundFullAtM = 22.f;
	constexpr float SoundSilentAtM = 60.f;

	/** Footsteps: one per stride, and anything longer than this is a placement, not a walk. */
	constexpr float StepLengthCm = 78.f;
	constexpr float StepTeleportCm = 150.f;

	/** The patch of road between the car door and where he lands: the scuffle comes from there. */
	constexpr float ScuffleXM = -2.6f;
	constexpr float ScuffleYM = 0.6f;
	constexpr float ScuffleZCm = 110.f;

	/** Position Rambo is thrown to, metres. */
	constexpr float RoadCentreXM = 0.7f;
	constexpr float RoadCentreYM = 0.1f;
	constexpr float CarSideXM = -2.2f;
	constexpr float CarSideYM = 0.45f;

	/** Where he washes, just short of the bucket so he is not inside it. */
	constexpr float KerbStandXM = 2.0f;
	constexpr float KerbStandYM = -11.6f;

	/** Speeds, cm/s. */
	constexpr float CopWalkSpeed = 165.f;
	constexpr float CopHurrySpeed = 215.f;

	enum class EPropMesh : uint8
	{
		Cube,
		Cylinder
	};
}

AGTAIndiaOpeningSequence::AGTAIndiaOpeningSequence()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TitleCard = FText::FromString(TEXT("NAVI MUMBAI"));
	TitleCardSubtitle = FText::FromString(TEXT("06:12  -  SECTOR 17"));
	ObjectiveText = FText::FromString(TEXT("Get up. Find out who dumped you here."));

	MakeDefaultLines(Lines);
	MakeDefaultCameraKeys(CameraKeys);
	MakeDefaultSounds(Sounds);
}

FString AGTAIndiaOpeningSequence::GetSignatureLine()
{
	return FString(TEXT("Gandi naali ka keeda saala."));
}

void AGTAIndiaOpeningSequence::MakeDefaultLines(TArray<FGTAIndiaOpeningLine>& OutLines)
{
	OutLines.Reset();

	auto Add = [&OutLines](float Time, const TCHAR* Speaker, const TCHAR* Line, const TCHAR* Gloss)
	{
		FGTAIndiaOpeningLine Entry;
		Entry.Time = Time;
		Entry.Speaker = Speaker;
		Entry.Line = Line;
		Entry.Gloss = Gloss;
		OutLines.Add(Entry);
	};

	Add(7.15f, TEXT("DRIVER"), TEXT("Utha ke lao isko. Fatafat."), TEXT("Get him up. Quickly."));
	Add(14.60f, TEXT("INSPECTOR"), *GetSignatureLine(), TEXT("A worm out of a filthy drain."));
	Add(16.60f, TEXT("INSPECTOR"), TEXT("Agli baar gali mein dikha, toh haddiyaan tod dunga."),
		TEXT("Show your face in this lane again and I will break your bones."));
	Add(35.10f, TEXT("RAMBO"), TEXT("Sab yaad hai mujhe."), TEXT("I remember every face."));
}

void AGTAIndiaOpeningSequence::MakeDefaultCameraKeys(TArray<FGTAIndiaCameraKey>& OutKeys)
{
	OutKeys.Reset();

	auto Add = [&OutKeys](float Time, int32 Shot, const FVector& Location, const FVector& Target, float Fov)
	{
		FGTAIndiaCameraKey Key;
		Key.Time = Time;
		Key.Shot = Shot;
		Key.LocationM = Location;
		Key.TargetM = Target;
		Key.FieldOfView = Fov;
		OutKeys.Add(Key);
	};

	// 0: face down in the gutter, lens almost on the tarmac.
	Add(0.0f, 0, FVector(1.30f, -0.95f, 0.30f), FVector(0.15f, -0.25f, 0.30f), 38.f);
	Add(4.4f, 0, FVector(1.05f, -0.78f, 0.34f), FVector(0.10f, -0.20f, 0.30f), 36.f);

	// 1: wide across the street as the SUV comes up the road.
	Add(4.5f, 1, FVector(8.2f, -9.6f, 3.30f), FVector(-6.0f, 2.6f, 1.10f), 55.f);
	Add(7.5f, 1, FVector(7.4f, -8.8f, 3.10f), FVector(-6.6f, 2.6f, 1.10f), 55.f);

	// 2: the left doors, from the road.
	Add(7.6f, 2, FVector(0.9f, -5.8f, 1.55f), FVector(-7.0f, -1.6f, 0.95f), 48.f);
	Add(9.5f, 2, FVector(0.4f, -5.2f, 1.45f), FVector(-6.6f, -1.4f, 0.95f), 46.f);

	// 3: the haul, low and close.
	Add(9.6f, 3, FVector(3.0f, -3.4f, 0.65f), FVector(-1.0f, 0.1f, 0.55f), 52.f);
	Add(12.5f, 3, FVector(2.4f, -3.0f, 0.60f), FVector(-0.4f, 0.1f, 0.50f), 50.f);

	// 4: the inspector from the ground, looking up.
	Add(12.6f, 4, FVector(0.35f, -1.05f, 0.24f), FVector(1.35f, 0.55f, 1.55f), 44.f);
	Add(17.4f, 4, FVector(0.42f, -1.15f, 0.27f), FVector(1.35f, 0.60f, 1.60f), 42.f);

	// 5: back at the car, doors closing.
	Add(17.5f, 5, FVector(-1.9f, -4.6f, 1.30f), FVector(-6.8f, -1.4f, 1.00f), 50.f);
	Add(20.5f, 5, FVector(-1.6f, -4.0f, 1.22f), FVector(-6.4f, -1.2f, 1.00f), 48.f);

	// 6: the SUV leaving, seen from the road beside him.
	Add(20.6f, 6, FVector(-0.6f, -1.6f, 0.45f), FVector(2.5f, 2.6f, 0.95f), 55.f);
	Add(25.4f, 6, FVector(0.6f, -2.0f, 0.60f), FVector(6.0f, 3.0f, 0.90f), 52.f);

	// 7: alone on the road.
	Add(25.5f, 7, FVector(3.1f, -4.2f, 1.55f), FVector(0.6f, 0.1f, 0.40f), 48.f);
	Add(29.6f, 7, FVector(3.3f, -4.6f, 1.42f), FVector(0.9f, 0.2f, 0.60f), 46.f);

	// 8: limping to the kerb.
	Add(29.7f, 8, FVector(4.6f, -8.2f, 1.30f), FVector(2.0f, -10.6f, 0.85f), 46.f);
	Add(33.9f, 8, FVector(4.2f, -9.0f, 1.22f), FVector(2.2f, -12.0f, 0.80f), 44.f);

	// 9: the tap and bucket.
	Add(34.0f, 9, FVector(3.9f, -10.2f, 1.02f), FVector(2.55f, -13.1f, 0.72f), 42.f);
	Add(End, 9, FVector(3.55f, -10.5f, 0.96f), FVector(2.55f, -13.2f, 0.70f), 40.f);
}

void AGTAIndiaOpeningSequence::MakeDefaultSounds(TArray<FGTAIndiaOpeningSound>& OutSounds)
{
	OutSounds.Reset();

	auto Add = [&OutSounds](const TCHAR* Cue, const TCHAR* Path, float Time, const TCHAR* Anchor, float Volume, bool bLoop)
	{
		FGTAIndiaOpeningSound& Sound = OutSounds.AddDefaulted_GetRef();
		Sound.Cue = FName(Cue);
		Sound.AssetPath = Path;
		Sound.Time = Time;
		Sound.Anchor = FName(Anchor);
		Sound.Volume = Volume;
		Sound.bLoop = bLoop;
	};

	// The two beds. They carry no start time: the scene starts them on the car and rides their gain
	// and pitch from its speed, so the siren arrives from up the road and the engine idles at the kerb.
	Add(TEXT("Siren"), TEXT("/Game/Audio/Story/S_Siren"), 0.f, TEXT("car"), SirenVolume, true);
	Add(TEXT("Engine"), TEXT("/Game/Audio/Story/S_Engine"), 0.f, TEXT("car"), EngineVolume, true);

	// One-shots, on the beats the cast and the camera already move on.
	Add(TEXT("DoorOpen"), TEXT("/Game/Audio/Story/S_DoorOpen"), DoorsOpen, TEXT("car"), 0.9f, false);
	Add(TEXT("Scuffle"), TEXT("/Game/Audio/Story/S_Scuffle"), DragStart - 0.2f, TEXT("street"), 0.9f, false);
	Add(TEXT("BodyFall"), TEXT("/Game/Audio/Story/S_BodyFall"), ThrowStart + 1.f, TEXT("rambo"), 1.f, false);
	Add(TEXT("Spit"), TEXT("/Game/Audio/Story/S_Spit"), SpitBeat, TEXT("inspector"), 0.85f, false);
	Add(TEXT("DoorClose"), TEXT("/Game/Audio/Story/S_DoorClose"), InsultEnd + 0.15f, TEXT("car"), 0.9f, false);
	Add(TEXT("BucketSplash"), TEXT("/Game/Audio/Story/S_WaterSplash"), WashStart + 0.8f, TEXT("bucket"), 1.f, false);

	// No cue time: UpdateAudio fires a step every StepLengthCm that a man walks (negative time).
	Add(TEXT("Footstep"), TEXT("/Game/Audio/Story/S_Footstep"), -1.f, TEXT("street"), 0.5f, false);
}

bool AGTAIndiaOpeningSequence::ValidateSchedule(const TArray<FGTAIndiaOpeningLine>& InLines,
	const TArray<FGTAIndiaCameraKey>& InKeys, float InSequenceSeconds, FString& OutError)
{
	if (InLines.Num() < 4)
	{
		OutError = FString::Printf(TEXT("only %d lines; the scene needs the driver, two from the inspector and Rambo"), InLines.Num());
		return false;
	}

	bool bHasSignature = false;
	for (int32 Index = 0; Index < InLines.Num(); ++Index)
	{
		const FGTAIndiaOpeningLine& Line = InLines[Index];
		if (Line.Speaker.IsEmpty() || Line.Line.IsEmpty())
		{
			OutError = FString::Printf(TEXT("line %d is empty"), Index);
			return false;
		}
		if (Line.Time < 0.f || Line.Time >= InSequenceSeconds)
		{
			OutError = FString::Printf(TEXT("line %d starts at %.1f s, outside 0..%.1f"), Index, Line.Time, InSequenceSeconds);
			return false;
		}
		if (Index > 0)
		{
			const float Previous = InLines[Index - 1].Time;
			const float Gap = Line.Time - Previous;
			if (Gap < 0.f)
			{
				OutError = FString::Printf(TEXT("line %d is not in time order"), Index);
				return false;
			}
			if (Gap < 0.4f)
			{
				OutError = FString::Printf(TEXT("lines %d and %d overlap (%.2f s apart)"), Index - 1, Index, Gap);
				return false;
			}
		}
		if (Line.Line == GetSignatureLine())
		{
			bHasSignature = true;
		}
	}

	if (!bHasSignature)
	{
		OutError = TEXT("the inspector's signature line is missing from the schedule");
		return false;
	}

	if (InKeys.Num() < 8)
	{
		OutError = FString::Printf(TEXT("only %d camera keys; the scene cannot be cut together"), InKeys.Num());
		return false;
	}

	for (int32 Index = 0; Index < InKeys.Num(); ++Index)
	{
		const FGTAIndiaCameraKey& Key = InKeys[Index];
		if (Key.Time < 0.f || Key.Time > InSequenceSeconds)
		{
			OutError = FString::Printf(TEXT("camera key %d is at %.1f s, outside the scene"), Index, Key.Time);
			return false;
		}
		if (Index > 0 && Key.Time < InKeys[Index - 1].Time)
		{
			OutError = FString::Printf(TEXT("camera key %d is not in time order"), Index);
			return false;
		}
		if (Key.FieldOfView < 20.f || Key.FieldOfView > 90.f)
		{
			OutError = FString::Printf(TEXT("camera key %d has a %.0f degree lens"), Index, Key.FieldOfView);
			return false;
		}
		if (FVector::DistSquared(Key.LocationM, Key.TargetM) < 0.04f)
		{
			OutError = FString::Printf(TEXT("camera key %d has its target on top of the lens"), Index);
			return false;
		}
	}

	return true;
}

bool AGTAIndiaOpeningSequence::ValidateSoundSchedule(const TArray<FGTAIndiaOpeningSound>& InSounds,
	float InSequenceSeconds, FString& OutError)
{
	if (InSounds.Num() == 0)
	{
		OutError = TEXT("the sound table is empty");
		return false;
	}

	TSet<FName> Seen;
	float PreviousTime = -1.f;
	bool bHasSiren = false;
	bool bHasEngine = false;
	bool bHasFootsteps = false;

	for (const FGTAIndiaOpeningSound& Sound : InSounds)
	{
		const FString Name = Sound.Cue.ToString();
		if (Sound.Cue.IsNone())
		{
			OutError = TEXT("a sound has no cue name");
			return false;
		}
		if (Seen.Contains(Sound.Cue))
		{
			OutError = FString::Printf(TEXT("%s is in the table twice"), *Name);
			return false;
		}
		Seen.Add(Sound.Cue);

		if (!Sound.AssetPath.StartsWith(TEXT("/Game/")))
		{
			OutError = FString::Printf(TEXT("%s has no game asset path (%s)"), *Name, *Sound.AssetPath);
			return false;
		}
		if (Sound.Volume <= 0.f || Sound.Volume > 2.f)
		{
			OutError = FString::Printf(TEXT("%s sits at volume %.2f"), *Name, Sound.Volume);
			return false;
		}
		if (Sound.Anchor.IsNone())
		{
			OutError = FString::Printf(TEXT("%s has no anchor to play from"), *Name);
			return false;
		}

		if (Sound.bLoop)
		{
			bHasSiren = bHasSiren || Sound.Cue == FName(TEXT("Siren"));
			bHasEngine = bHasEngine || Sound.Cue == FName(TEXT("Engine"));
			continue;
		}

		if (Sound.Time < 0.f)
		{
			// Off the clock, fired by hand. Only the footsteps are allowed to be, and they must be here.
			if (Sound.Cue != FName(TEXT("Footstep")))
			{
				OutError = FString::Printf(TEXT("%s has no start time and is not the footsteps"), *Name);
				return false;
			}
			bHasFootsteps = true;
			continue;
		}

		if (Sound.Time >= InSequenceSeconds)
		{
			OutError = FString::Printf(TEXT("%s starts at %.2f s, past the end of the scene"), *Name, Sound.Time);
			return false;
		}
		if (Sound.Time < PreviousTime)
		{
			OutError = FString::Printf(TEXT("%s starts before the cue above it"), *Name);
			return false;
		}
		PreviousTime = Sound.Time;
	}

	if (!bHasSiren || !bHasEngine)
	{
		OutError = TEXT("the siren and the engine are both needed for the car to arrive and leave");
		return false;
	}
	if (!bHasFootsteps)
	{
		OutError = TEXT("the table has no footsteps");
		return false;
	}

	return true;
}

void AGTAIndiaOpeningSequence::BeginPlay()
{
	Super::BeginPlay();

	FString Error;
	if (!ValidateSchedule(Lines, CameraKeys, SequenceSeconds, Error))
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia opening: schedule problem - %s"), *Error);
	}
	if (!ValidateSoundSchedule(Sounds, SequenceSeconds, Error))
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia opening: sound problem - %s"), *Error);
	}
}

FVector AGTAIndiaOpeningSequence::At(float XM, float YM, float ZCm) const
{
	return FVector(GetActorLocation().X + XM * 100.f, GetActorLocation().Y + YM * 100.f, GroundZ + ZCm);
}

FVector AGTAIndiaOpeningSequence::AtM(const FVector& Metres) const
{
	return At(Metres.X, Metres.Y, Metres.Z * 100.f);
}

float AGTAIndiaOpeningSequence::FindGroundZAt(const FVector& WorldLocation) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return GroundZ;
	}

	const FVector Start = FVector(WorldLocation.X, WorldLocation.Y, WorldLocation.Z + 400.f);
	const FVector EndPoint = FVector(WorldLocation.X, WorldLocation.Y, WorldLocation.Z - 600.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaOpeningGround), false, this);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, EndPoint, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint.Z;
	}

	// The road surface is 15 cm thick; if the city has not streamed in yet, use that.
	return GetActorLocation().Z + 15.f;
}

float AGTAIndiaOpeningSequence::SmoothStep(float Alpha)
{
	const float Clamped = FMath::Clamp(Alpha, 0.f, 1.f);
	return Clamped * Clamped * (3.f - 2.f * Clamped);
}

void AGTAIndiaOpeningSequence::StartSequence()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!World || !PC || !Pawn)
	{
		return;
	}

	if (bAllowCommandLineSkip && FParse::Param(FCommandLine::Get(), TEXT("NoOpening")))
	{
		UE_LOG(LogTemp, Log, TEXT("GTAIndia opening: skipped (-NoOpening)"));
		bFinished = true;
		return;
	}

	AGTAIndiaPlayerCharacter* Rambo = Cast<AGTAIndiaPlayerCharacter>(Pawn);
	if (!Rambo)
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia opening: the player pawn is not AGTAIndiaPlayerCharacter; skipping the scene"));
		bFinished = true;
		return;
	}

	Player = Rambo;
	PlayerController = PC;
	Cinematic = UGTAIndiaCinematicSubsystem::Get(World);
	GroundZ = FindGroundZAt(GetActorLocation());

	SpawnCast();
	SpawnProps();

	PlacePlayerFeet(At(RamboStartXM, RamboStartYM, 0.f));
	Rambo->SetActorRotation(FRotator::ZeroRotator);
	if (UCharacterMovementComponent* Movement = Rambo->GetCharacterMovement())
	{
		Movement->DisableMovement();
	}
	if (UGTAIndiaPrimitiveBodyComponent* Body = Rambo->GetBody())
	{
		Body->ForcePose(EGTAIndiaBodyPose::Lying);
	}
	RamboPose = EGTAIndiaBodyPose::Lying;

	// The player cannot move or shoot until the scene hands control back.
	Rambo->DisableInput(PC);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);

	FActorSpawnParameters CameraParams;
	CameraParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CinematicCamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, CameraParams);
	if (CinematicCamera)
	{
		if (UCameraComponent* Camera = CinematicCamera->GetCameraComponent())
		{
			Camera->SetFieldOfView(45.f);
		}
		PC->SetViewTargetWithBlend(CinematicCamera, 0.f);
	}

	if (Cinematic.IsValid())
	{
		Cinematic->BeginCinematic();
		Cinematic->SetLetterbox(0.f);
		Cinematic->SetObjective(FText::GetEmpty());
	}

	// One traffic manager in the map; a loop body that breaks would be flagged as unreachable code.
	AGTAIndiaTrafficManager* Traffic = nullptr;
	for (TActorIterator<AGTAIndiaTrafficManager> It(World); It; ++It)
	{
		if (Traffic == nullptr)
		{
			Traffic = *It;
		}
	}
	PausedTraffic = Traffic;
	if (PausedTraffic.IsValid())
	{
		PausedTraffic->SetActorTickEnabled(false);
		bTrafficPaused = true;
	}

	LoadSounds();
	StartCarAudio();

	// Everyone whose feet should be heard. The men in the car are attached to it and skipped there.
	FootstepTracks.Reset();
	auto TrackSteps = [this](AActor* Walker)
	{
		if (Walker)
		{
			FFootstepTrack& Track = FootstepTracks.AddDefaulted_GetRef();
			Track.Walker = Walker;
			Track.LastFeet = Walker->GetActorLocation();
		}
	};
	TrackSteps(Rambo);
	TrackSteps(ConstableA);
	TrackSteps(ConstableB);
	TrackSteps(Inspector);
	TrackSteps(Driver);

	PreviousCarX = CarStartXM;
	bPlaying = true;
	ActiveLine = INDEX_NONE;

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening: started at %s (ground %.0f cm, %d lines, %d camera set-ups, traffic paused=%d)"),
		*GetActorLocation().ToCompactString(), GroundZ, Lines.Num(), CameraKeys.Num(), bTrafficPaused ? 1 : 0);
}

void AGTAIndiaOpeningSequence::SpawnCast()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	const FTransform SpawnTransform(FRotator::ZeroRotator, At(0.f, 0.f, 0.f));

	auto SpawnOfficer = [&](EGTAIndiaDutyRole Role, int32 Seed) -> AGTAIndiaStoryCharacter*
	{
		AGTAIndiaStoryCharacter* Officer = World->SpawnActor<AGTAIndiaStoryCharacter>(
			AGTAIndiaStoryCharacter::StaticClass(), SpawnTransform, Params);
		if (Officer)
		{
			Officer->Configure(Role, Seed);
		}
		return Officer;
	};

	ConstableA = SpawnOfficer(EGTAIndiaDutyRole::Constable, 6101);
	ConstableB = SpawnOfficer(EGTAIndiaDutyRole::Constable, 6102);
	Inspector = SpawnOfficer(EGTAIndiaDutyRole::Inspector, 6200);
	Driver = SpawnOfficer(EGTAIndiaDutyRole::Driver, 6001);

	AGTAIndiaPoliceBolero* Car = World->SpawnActor<AGTAIndiaPoliceBolero>(
		AGTAIndiaPoliceBolero::StaticClass(), FTransform(FRotator::ZeroRotator, At(CarStartXM, CarLaneYM, 0.f)), Params);
	if (Car)
	{
		Car->SetActorRotation(FRotator::ZeroRotator);
		Car->SetBeaconActive(false);
	}
	PoliceCar = Car;

	// All four ride in the cab from the first frame, in the seats they will stay in: the glass is
	// see-through, so the arrival has to look like a car with a crew in it, not an empty shell.
	// Seat 0 is front right (right-hand drive), 1 front left, 2 and 3 on the back bench.
	SeatOccupant(Driver, 0);
	SeatOccupant(Inspector, 1);
	SeatOccupant(ConstableA, 2);
	SeatOccupant(ConstableB, 3);

	bCastSpawned = true;

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening: cast %s, constables %s, driver %s, patched=%d"),
		Inspector ? TEXT("spawned") : TEXT("MISSING"),
		(ConstableA && ConstableB) ? TEXT("spawned") : TEXT("MISSING"),
		Driver ? TEXT("spawned") : TEXT("MISSING"),
		bool(ConstableA && ConstableB && Inspector && Driver && PoliceCar));
}

void AGTAIndiaOpeningSequence::SpawnProps()
{
	UWorld* World = GetWorld();
	if (!World || bPropsSpawned)
	{
		return;
	}

	PropsRoot = NewObject<USceneComponent>(this, TEXT("Props"));
	PropsRoot->SetupAttachment(SceneRoot);
	PropsRoot->RegisterComponent();

	// Runtime, so LoadObject rather than ConstructorHelpers: FObjectFinder may only run in a constructor.
	auto AddProp = [this](const TCHAR* Name, EPropMesh Mesh, const FVector& WorldLocation, const FVector& Scale,
		const TCHAR* MaterialPath) -> UStaticMeshComponent*
	{
		UStaticMesh* StaticMesh = Mesh == EPropMesh::Cylinder
			? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))
			: LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!StaticMesh)
		{
			return nullptr;
		}

		const FName UniqueName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Name));
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, UniqueName);
		Part->SetupAttachment(PropsRoot);
		Part->SetStaticMesh(StaticMesh);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(true);
		if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
		{
			Part->SetMaterial(0, Material);
		}
		Part->RegisterComponent();
		Part->SetWorldLocation(WorldLocation);
		AddInstanceComponent(Part);
		PropParts.Add(Part);
		return Part;
	};

	const FVector BucketWorld = At(BucketXM, BucketYM, 0.f);
	const float BucketGround = FindGroundZAt(BucketWorld);
	const float BaseX = BucketWorld.X;
	const float BaseY = BucketWorld.Y;

	// A municipal tap on a low concrete plinth, a steel bucket under it and a puddle.
	AddProp(TEXT("Plinth"), EPropMesh::Cube, FVector(BaseX + 55.f, BaseY - 28.f, BucketGround + 4.f),
		FVector(1.05f, 1.35f, 0.08f), TEXT("/Game/City/Materials/M_Concrete"));
	AddProp(TEXT("TapPipe"), EPropMesh::Cylinder, FVector(BaseX + 48.f, BaseY - 58.f, BucketGround + 56.f),
		FVector(0.07f, 0.07f, 1.12f), TEXT("/Game/City/Characters/M_PropMetal"));
	AddProp(TEXT("TapSpout"), EPropMesh::Cube, FVector(BaseX + 48.f, BaseY - 38.f, BucketGround + 110.f),
		FVector(0.07f, 0.36f, 0.06f), TEXT("/Game/City/Characters/M_PropMetal"));
	AddProp(TEXT("TapHandle"), EPropMesh::Cube, FVector(BaseX + 48.f, BaseY - 62.f, BucketGround + 118.f),
		FVector(0.22f, 0.05f, 0.04f), TEXT("/Game/City/Characters/M_PropMetal"));

	AddProp(TEXT("Bucket"), EPropMesh::Cylinder, FVector(BaseX, BaseY, BucketGround + 26.f),
		FVector(0.44f, 0.44f, 0.52f), TEXT("/Game/City/Characters/M_PropMetal"));
	AddProp(TEXT("BucketWater"), EPropMesh::Cylinder, FVector(BaseX, BaseY, BucketGround + 46.f),
		FVector(0.37f, 0.37f, 0.02f), TEXT("/Game/City/Materials/M_Water"));

	AddProp(TEXT("Puddle"), EPropMesh::Cylinder, FVector(BaseX + 18.f, BaseY + 46.f, BucketGround + 1.f),
		FVector(1.55f, 1.15f, 0.02f), TEXT("/Game/City/Materials/M_Water"));

	bPropsSpawned = true;
}

void AGTAIndiaOpeningSequence::PlacePlayerFeet(const FVector& FeetWorld)
{
	AGTAIndiaPlayerCharacter* Rambo = Player.Get();
	if (!Rambo)
	{
		return;
	}

	const float HalfHeight = Rambo->GetCapsuleComponent()
		? Rambo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 90.f;
	Rambo->SetActorLocation(FVector(FeetWorld.X, FeetWorld.Y, FeetWorld.Z + HalfHeight), false, nullptr,
		ETeleportType::TeleportPhysics);
}

void AGTAIndiaOpeningSequence::WalkTo(AGTAIndiaStoryCharacter* Actor, const FVector& TargetFeet, float SpeedCmS, float DeltaSeconds)
{
	if (!Actor)
	{
		return;
	}

	FVector Location = Actor->GetActorLocation();
	FVector Delta(TargetFeet.X - Location.X, TargetFeet.Y - Location.Y, 0.f);
	const float Distance = Delta.Size();

	if (Distance < 6.f)
	{
		if (UGTAIndiaPrimitiveBodyComponent* Body = Actor->GetBody())
		{
			Body->SetLocomotionSpeed(0.f);
		}
		return;
	}

	const FVector Step = Delta / Distance * FMath::Min(Distance, SpeedCmS * DeltaSeconds);
	Location += Step;
	Actor->SetActorLocation(Location);
	Actor->FaceLocation(Location + Step);

	if (UGTAIndiaPrimitiveBodyComponent* Body = Actor->GetBody())
	{
		Body->SetLocomotionSpeed(SpeedCmS);
	}
}

void AGTAIndiaOpeningSequence::UpdateCar(float DeltaSeconds)
{
	if (!PoliceCar)
	{
		return;
	}

	float CarX = CarStopXM;
	float Pitch = 0.f;
	bool bGone = false;

	if (Elapsed < ArrivalEnd)
	{
		const float Alpha = FMath::Clamp(Elapsed / ArrivalEnd, 0.f, 1.f);
		const float Ease = 1.f - FMath::Pow(1.f - Alpha, 2.6f);
		CarX = FMath::Lerp(CarStartXM, CarStopXM, Ease);
	}

	// Nose dip as the brakes bite.
	if (Elapsed > ArrivalEnd - 1.1f && Elapsed < ArrivalEnd + 0.1f)
	{
		const float Alpha = FMath::Clamp((Elapsed - (ArrivalEnd - 1.1f)) / 1.2f, 0.f, 1.f);
		Pitch = -3.4f * FMath::Sin(Alpha * PI);
	}

	if (Elapsed >= DepartureStart)
	{
		const float Time = Elapsed - DepartureStart;
		CarX = CarStopXM + 2.6f * Time * Time;  // 5.2 m/s², no wheelspin, no drama
		bGone = CarX > CarStopXM + 58.f;
	}

	PoliceCar->SetActorLocation(FVector(GetActorLocation().X + CarX * 100.f, GetActorLocation().Y + CarLaneYM * 100.f, GroundZ));
	PoliceCar->SetActorRotation(FRotator::ZeroRotator);

	const float SpeedCmS = DeltaSeconds > 0.f ? (CarX - PreviousCarX) * 100.f / DeltaSeconds : 0.f;
	CarSpeedCmS = SpeedCmS;
	PreviousCarX = CarX;
	PoliceCar->SetWheelSpeedCmS(FMath::Abs(SpeedCmS) < 8.f ? 0.f : SpeedCmS);
	PoliceCar->SetBrakePitch(Pitch);
	PoliceCar->SetBeaconActive(Elapsed > ArrivalEnd - 1.4f && Elapsed < DepartureStart + 4.5f);

	const bool bDoorsOpen = Elapsed >= DoorsOpen && Elapsed < InsultEnd + 0.2f;
	PoliceCar->SetDoorMask(bDoorsOpen ? 0x3 : 0);

	if (bGone)
	{
		PoliceCar->SetActorHiddenInGame(true);
		bCarDeparted = true;

		// The beds are attached to the car; with the car out of sight there is nothing left to hear.
		if (EngineAudio)
		{
			EngineAudio->Stop();
			EngineAudio = nullptr;
		}
		if (SirenAudio)
		{
			SirenAudio->Stop();
			SirenAudio = nullptr;
		}
	}
}

void AGTAIndiaOpeningSequence::SeatOccupant(AGTAIndiaStoryCharacter* Officer, int32 Seat)
{
	if (!Officer)
	{
		return;
	}

	if (PoliceCar)
	{
		// Attached, not merely placed: the car is moving for most of the scene, and a man in a seat
		// has to travel with it.
		Officer->AttachToActor(PoliceCar, FAttachmentTransformRules::KeepWorldTransform);
		Officer->SetActorRelativeLocation(AGTAIndiaPoliceBolero::GetSeatOffsetCm(Seat));
		Officer->SetActorRelativeRotation(FRotator::ZeroRotator);
	}

	if (UGTAIndiaPrimitiveBodyComponent* Body = Officer->GetBody())
	{
		Body->SetLocomotionSpeed(0.f);
	}
	Officer->SetActorHiddenInGame(false);
	Officer->SetPose(EGTAIndiaBodyPose::Seated);
}

void AGTAIndiaOpeningSequence::UnseatOccupant(AGTAIndiaStoryCharacter* Officer, const FVector& FeetWorld)
{
	if (!Officer)
	{
		return;
	}

	Officer->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Officer->SetActorLocation(FeetWorld);
	Officer->SetActorRotation(FRotator(0.f, Officer->GetActorRotation().Yaw, 0.f));

	// Hand the pose back to locomotion, or he would walk out of the car still sitting down.
	if (UGTAIndiaPrimitiveBodyComponent* Body = Officer->GetBody())
	{
		Body->ReleasePose();
	}
}

void AGTAIndiaOpeningSequence::UpdateCast(float DeltaSeconds)
{
	AGTAIndiaPlayerCharacter* Rambo = Player.Get();
	if (!Rambo || !PoliceCar)
	{
		return;
	}

	// Hiding the car does not hide the men attached to it; they left with it, so stop drawing them.
	if (bCarDeparted)
	{
		AGTAIndiaStoryCharacter* Men[4] = { ConstableA, ConstableB, Inspector, Driver };
		for (AGTAIndiaStoryCharacter* Man : Men)
		{
			if (Man)
			{
				Man->SetActorHiddenInGame(true);
			}
		}
		return;
	}

	const FVector Anchor = GetActorLocation();
	const FVector CarLocation = PoliceCar->GetActorLocation();
	const float CarX = (CarLocation.X - Anchor.X) / 100.f;
	const float CarY = (CarLocation.Y - Anchor.Y) / 100.f;

	// --- two constables out of the rear-left door, grab, haul, throw, back in ---
	if (Elapsed >= DragStart && Elapsed < DragEnd + 0.4f)
	{
		const FVector DoorA = At(CarX - 1.05f, CarY - 1.45f, 0.f);
		const FVector DoorB = At(CarX - 1.85f, CarY - 1.35f, 0.f);

		if (!bConstablesOut)
		{
			UnseatOccupant(ConstableA, DoorA);
			UnseatOccupant(ConstableB, DoorB);
			bConstablesOut = true;
		}

		const FVector RamboFeet = Rambo->GetActorLocation();
		const bool bHauling = Elapsed >= DragHold && Elapsed < ThrowStart + 1.0f;

		FVector TargetA = At(-1.55f, -1.45f, 0.f);
		FVector TargetB = At(-0.35f, 1.15f, 0.f);
		if (bHauling)
		{
			// Stay on his shoulders while he is dragged and thrown.
			TargetA = FVector(RamboFeet.X - 85.f, RamboFeet.Y - 95.f, RamboFeet.Z - 90.f);
			TargetB = FVector(RamboFeet.X + 65.f, RamboFeet.Y + 105.f, RamboFeet.Z - 90.f);
		}
		else if (Elapsed >= ThrowStart + 1.0f)
		{
			// Back to the doors.
			TargetA = DoorA;
			TargetB = DoorB;
		}

		const float Speed = Elapsed >= ThrowStart + 1.0f ? CopHurrySpeed : CopWalkSpeed;
		WalkTo(ConstableA, TargetA, Speed, DeltaSeconds);
		WalkTo(ConstableB, TargetB, Speed, DeltaSeconds);
	}
	else if (bConstablesOut)
	{
		// Back on the bench for the second half of the scene, so the departure is a full car again.
		SeatOccupant(ConstableA, 2);
		SeatOccupant(ConstableB, 3);
		bConstablesOut = false;
	}

	// --- the inspector gets out, stands over him, spits, then leaves ---
	if (Elapsed >= InsultStart && Elapsed < InsultEnd + 0.4f)
	{
		const FVector Door = At(CarX + 0.55f, CarY - 1.55f, 0.f);
		if (!bInspectorOut)
		{
			UnseatOccupant(Inspector, Door);
			if (Inspector)
			{
				Inspector->SetPose(EGTAIndiaBodyPose::Walk);
			}
			bInspectorOut = true;
		}

		if (Inspector)
		{
			const FVector StandOver = At(1.35f, 0.55f, 0.f);
			if (Elapsed < 14.6f)
			{
				WalkTo(Inspector, StandOver, 150.f, DeltaSeconds);
			}
			else if (Elapsed < 17.4f)
			{
				Inspector->GetBody()->SetLocomotionSpeed(0.f);
				Inspector->SetPose(EGTAIndiaBodyPose::Idle);
				Inspector->FaceLocation(Rambo->GetActorLocation() + FVector(0.f, 0.f, 40.f));

				if (!bSpitDone && Elapsed >= SpitBeat)
				{
					Inspector->PlaySpit();
					bSpitDone = true;
				}
			}
			else
			{
				Inspector->SetPose(EGTAIndiaBodyPose::Walk);
				WalkTo(Inspector, Door, CopWalkSpeed, DeltaSeconds);
			}
		}
	}
	else if (bInspectorOut)
	{
		SeatOccupant(Inspector, 1);
		bInspectorOut = false;
	}
}

void AGTAIndiaOpeningSequence::UpdateRambo(float DeltaSeconds)
{
	AGTAIndiaPlayerCharacter* Rambo = Player.Get();
	UGTAIndiaPrimitiveBodyComponent* Body = Rambo ? Rambo->GetBody() : nullptr;
	if (!Rambo || !Body)
	{
		return;
	}

	const FVector StartFeet = At(RamboStartXM, RamboStartYM, 0.f);
	const FVector CarSide = At(CarSideXM, CarSideYM, 0.f);
	const FVector Centre = At(RoadCentreXM, RoadCentreYM, 0.f);
	const FVector Kerb = At(KerbStandXM, KerbStandYM, 0.f);

	FVector Feet = StartFeet;
	float Yaw = 0.f;
	float Lift = 0.f;
	EGTAIndiaBodyPose Pose = EGTAIndiaBodyPose::Lying;

	if (Elapsed < DragHold)
	{
		// Face down where they threw him last night.
	}
	else if (Elapsed < ThrowStart)
	{
		const float Alpha = SmoothStep((Elapsed - DragHold) / (ThrowStart - DragHold));
		Feet = FMath::Lerp(StartFeet, CarSide, Alpha);
		Yaw = 200.f;
		Pose = EGTAIndiaBodyPose::Arrested;
	}
	else if (Elapsed < ThrowStart + 1.f)
	{
		const float Alpha = SmoothStep(Elapsed - ThrowStart);
		Feet = FMath::Lerp(CarSide, Centre, Alpha);
		Lift = FMath::Sin(Alpha * PI) * 45.f;
		Pose = EGTAIndiaBodyPose::Lying;
	}
	else if (Elapsed < RecoveryStart + 0.8f)
	{
		Feet = Centre;
	}
	else if (Elapsed < RecoveryStart + 2.6f)
	{
		Feet = Centre;
		Pose = EGTAIndiaBodyPose::PushingUp;
	}
	else if (Elapsed < RecoveryStart + 3.8f)
	{
		Feet = Centre;
		Pose = EGTAIndiaBodyPose::Idle;
	}
	else if (Elapsed < WashStart)
	{
		const float Alpha = SmoothStep((Elapsed - (RecoveryStart + 3.8f)) / (WashStart - (RecoveryStart + 3.8f)));
		Feet = FMath::Lerp(Centre, Kerb, Alpha);
		Yaw = FMath::RadiansToDegrees(FMath::Atan2(Kerb.Y - Centre.Y, Kerb.X - Centre.X));
		Pose = EGTAIndiaBodyPose::Walk;
	}
	else
	{
		Feet = Kerb;
		Yaw = FMath::RadiansToDegrees(FMath::Atan2(-160.f, 60.f));
		Pose = Elapsed < WashStart + 0.8f ? EGTAIndiaBodyPose::Kneel
			: Elapsed < WashStart + 3.2f ? EGTAIndiaBodyPose::WashFace
			: EGTAIndiaBodyPose::Idle;
	}

	PlacePlayerFeet(Feet + FVector(0.f, 0.f, Lift));
	Rambo->SetActorRotation(FRotator(0.f, Yaw, 0.f));

	if (Pose != RamboPose)
	{
		RamboPose = Pose;
		Body->ForcePose(Pose);
	}
	Body->SetLocomotionSpeed(Pose == EGTAIndiaBodyPose::Walk ? 320.f : 0.f);
}

void AGTAIndiaOpeningSequence::UpdateCamera()
{
	if (!CinematicCamera || CameraKeys.Num() == 0)
	{
		return;
	}

	int32 Index = 0;
	for (int32 KeyIndex = 0; KeyIndex < CameraKeys.Num(); ++KeyIndex)
	{
		if (CameraKeys[KeyIndex].Time <= Elapsed)
		{
			Index = KeyIndex;
		}
	}

	const FGTAIndiaCameraKey& Key = CameraKeys[Index];
	FVector LocationM = Key.LocationM;
	FVector TargetM = Key.TargetM;
	float FieldOfView = Key.FieldOfView;

	if (Index + 1 < CameraKeys.Num() && CameraKeys[Index + 1].Shot == Key.Shot)
	{
		const FGTAIndiaCameraKey& Next = CameraKeys[Index + 1];
		const float Span = Next.Time - Key.Time;
		const float Alpha = Span > KINDA_SMALL_NUMBER ? SmoothStep((Elapsed - Key.Time) / Span) : 1.f;
		LocationM = FMath::Lerp(Key.LocationM, Next.LocationM, Alpha);
		TargetM = FMath::Lerp(Key.TargetM, Next.TargetM, Alpha);
		FieldOfView = FMath::Lerp(Key.FieldOfView, Next.FieldOfView, Alpha);
	}

	const FVector Eye = AtM(LocationM);
	const FVector Look = AtM(TargetM);
	CinematicCamera->SetActorLocation(Eye);
	CinematicCamera->SetActorRotation((Look - Eye).Rotation());

	if (UCameraComponent* Camera = CinematicCamera->GetCameraComponent())
	{
		Camera->SetFieldOfView(FieldOfView);
	}
}

void AGTAIndiaOpeningSequence::UpdateSubtitles()
{
	if (!Cinematic.IsValid())
	{
		return;
	}

	int32 Active = INDEX_NONE;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const float NextTime = (Index + 1 < Lines.Num()) ? Lines[Index + 1].Time : SequenceSeconds;
		if (Elapsed >= Lines[Index].Time && Elapsed < NextTime)
		{
			Active = Index;
			break;
		}
	}

	if (Active != ActiveLine)
	{
		ActiveLine = Active;
		if (Active == INDEX_NONE)
		{
			Cinematic->ClearSubtitle();
		}
		else
		{
			Cinematic->SetSubtitle(FText::FromString(Lines[Active].Speaker), FText::FromString(Lines[Active].Line),
				FText::FromString(Lines[Active].Gloss));
		}
	}
}

void AGTAIndiaOpeningSequence::UpdateTitleCard()
{
	if (!Cinematic.IsValid())
	{
		return;
	}

	Cinematic->SetLetterbox(SmoothStep(Elapsed / 0.8f));

	float Alpha = 0.f;
	if (Elapsed >= 0.8f && Elapsed < 4.4f)
	{
		Alpha = FMath::Clamp((Elapsed - 0.8f) / 1.0f, 0.f, 1.f);
	}
	else if (Elapsed >= 4.4f && Elapsed < 5.6f)
	{
		Alpha = 1.f - FMath::Clamp((Elapsed - 4.4f) / 1.2f, 0.f, 1.f);
	}
	Cinematic->SetTitleCard(TitleCard, TitleCardSubtitle, Alpha);
}

void AGTAIndiaOpeningSequence::LoadSounds()
{
	LoadedSounds.Reset();

	for (const FGTAIndiaOpeningSound& Sound : Sounds)
	{
		if (Sound.AssetPath.IsEmpty())
		{
			continue;
		}

		if (USoundBase* Clip = LoadObject<USoundBase>(nullptr, *Sound.AssetPath))
		{
			LoadedSounds.Add(Sound.Cue, Clip);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("GTAIndia opening audio: %s is missing (%s); that cue stays silent"),
				*Sound.Cue.ToString(), *Sound.AssetPath);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening audio: %d of %d sounds loaded"), LoadedSounds.Num(), Sounds.Num());
}

void AGTAIndiaOpeningSequence::StartCarAudio()
{
	if (!PoliceCar || !PoliceCar->GetRootComponent())
	{
		return;
	}

	auto StartBed = [this](FName Cue, TObjectPtr<UAudioComponent>& Component)
	{
		const TObjectPtr<USoundBase>* Clip = LoadedSounds.Find(Cue);
		if (!Clip || !*Clip)
		{
			return;
		}

		// Attached and not auto-destroyed: the bed rides with the car for the whole shot, and the
		// scene decides when it has gone quiet.
		Component = UGameplayStatics::SpawnSoundAttached(*Clip, PoliceCar->GetRootComponent(), NAME_None,
			FVector(0.f, 0.f, 70.f), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset,
			true, 0.f, 1.f, 0.f, nullptr, nullptr, false);
	};

	StartBed(FName(TEXT("Engine")), EngineAudio);
	StartBed(FName(TEXT("Siren")), SirenAudio);

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening audio: engine bed=%d siren bed=%d"),
		EngineAudio ? 1 : 0, SirenAudio ? 1 : 0);
}

FVector AGTAIndiaOpeningSequence::AnchorLocation(FName Anchor) const
{
	const FVector CarPoint = PoliceCar
		? PoliceCar->GetActorLocation() + FVector(-90.f, -130.f, 70.f)
		: At(CarStopXM, CarLaneYM, 70.f);

	if (Anchor == FName(TEXT("car")))
	{
		// At the flank, door height, so the doors, the engine and the body all read as one car.
		return CarPoint;
	}
	if (Anchor == FName(TEXT("inspector")))
	{
		return Inspector ? Inspector->GetActorLocation() + FVector(0.f, 0.f, 140.f) : CarPoint;
	}
	if (Anchor == FName(TEXT("rambo")))
	{
		const AGTAIndiaPlayerCharacter* Rambo = Player.Get();
		return Rambo ? FVector(Rambo->GetActorLocation().X, Rambo->GetActorLocation().Y, GroundZ + 25.f) : CarPoint;
	}
	if (Anchor == FName(TEXT("bucket")))
	{
		const FVector Base = At(BucketXM, BucketYM, 0.f);
		return FVector(Base.X, Base.Y, FindGroundZAt(Base) + 45.f);
	}

	return At(ScuffleXM, ScuffleYM, ScuffleZCm);
}

void AGTAIndiaOpeningSequence::PlayCue(FName Cue, const FVector& Location, float Pitch)
{
	const FGTAIndiaOpeningSound* Definition = Sounds.FindByPredicate(
		[Cue](const FGTAIndiaOpeningSound& Sound) { return Sound.Cue == Cue; });
	const TObjectPtr<USoundBase>* Clip = LoadedSounds.Find(Cue);
	if (!Definition || !Clip || !*Clip)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(this, *Clip, Location, FRotator::ZeroRotator,
		Definition->Volume, Pitch);

	// Steps would bury the cue sheet in the log; the count at the end covers them.
	if (Cue != FName(TEXT("Footstep")))
	{
		UE_LOG(LogTemp, Log, TEXT("GTAIndia opening audio: %.2f s %s from %s"),
			Elapsed, *Cue.ToString(), *Location.ToCompactString());
	}
}

void AGTAIndiaOpeningSequence::UpdateAudio(float DeltaSeconds)
{
	// --- the cue sheet -------------------------------------------------------------------------
	for (const FGTAIndiaOpeningSound& Sound : Sounds)
	{
		if (Sound.bLoop || Sound.Time < 0.f || Elapsed < Sound.Time || PlayedCues.Contains(Sound.Cue))
		{
			continue;
		}

		PlayedCues.Add(Sound.Cue);
		PlayCue(Sound.Cue, AnchorLocation(Sound.Anchor));
	}

	// --- the car's two beds ---------------------------------------------------------------------
	if (EngineAudio || SirenAudio)
	{
		const float DistanceM = PoliceCar
			? FVector::Dist2D(PoliceCar->GetActorLocation(), GetActorLocation()) * 0.01f
			: SoundSilentAtM;

		// Placeholder clips carry no attenuation asset, so the fall-off is worked out here instead.
		const float DistanceGain = FMath::Clamp(
			(SoundSilentAtM - DistanceM) / (SoundSilentAtM - SoundFullAtM), 0.f, 1.f);
		const float Throttle = FMath::Clamp(FMath::Abs(CarSpeedCmS) * 0.01f / 13.f, 0.f, 1.f);

		if (EngineAudio)
		{
			// Idle when it stops at the kerb, a hard pull when it leaves.
			EngineAudio->SetVolumeMultiplier(EngineVolume * (0.28f + 0.72f * Throttle) * DistanceGain);
			EngineAudio->SetPitchMultiplier(0.66f + 0.4f * Throttle);
		}

		if (SirenAudio)
		{
			// In over the arrival, out again as it pulls away: the siren is what tells the audience a
			// police car is coming before they can see it, and that it is gone once they can't.
			const float Arrive = FMath::Clamp(Elapsed / 0.8f, 0.f, 1.f)
				* FMath::Clamp((ArrivalEnd + 0.7f - Elapsed) / 1.2f, 0.f, 1.f);
			const float Leave = FMath::Clamp((Elapsed - DepartureStart) / 0.4f, 0.f, 1.f)
				* FMath::Clamp((DepartureStart + 5.5f - Elapsed) / 1.6f, 0.f, 1.f);
			SirenAudio->SetVolumeMultiplier(SirenVolume * FMath::Max(Arrive, Leave) * DistanceGain);
		}

		// A wave the import could not mark as looping would run out and leave a hole in the mix; it is
		// re-cued just before the end so the bed is continuous either way.
		auto KeepBedAlive = [DeltaSeconds](UAudioComponent* Component, float& CueSeconds)
		{
			if (!Component || !Component->Sound)
			{
				return;
			}

			CueSeconds += DeltaSeconds;
			const USoundWave* Wave = Cast<USoundWave>(Component->Sound);
			if (!Wave || Wave->bLooping || Wave->Duration <= 0.f || CueSeconds < Wave->Duration - 0.06f)
			{
				return;
			}

			CueSeconds = 0.f;
			Component->Play();
		};

		KeepBedAlive(EngineAudio, EngineCueSeconds);
		KeepBedAlive(SirenAudio, SirenCueSeconds);
	}

	// --- footsteps ------------------------------------------------------------------------------
	// Nobody is driven by a rig yet, so a man is heard by the ground he covers: one step per stride.
	// Men sitting in the car are attached to it and do not step, and a cut is not a stride.
	for (FFootstepTrack& Track : FootstepTracks)
	{
		AActor* Walker = Track.Walker.Get();
		if (!Walker)
		{
			continue;
		}

		const FVector Feet = Walker->GetActorLocation();
		if (Walker->IsHidden() || Walker->GetAttachParentActor())
		{
			Track.LastFeet = Feet;
			continue;
		}
		if (Track.LastFeet.IsZero())
		{
			Track.LastFeet = Feet;
			continue;
		}

		const float Moved = FVector::Dist2D(Feet, Track.LastFeet);
		Track.LastFeet = Feet;

		if (Moved > StepTeleportCm)
		{
			Track.CarriedCm = 0.f;
			continue;
		}

		Track.CarriedCm += Moved;
		while (Track.CarriedCm >= StepLengthCm)
		{
			Track.CarriedCm -= StepLengthCm;
			PlayCue(FName(TEXT("Footstep")), Feet, FMath::FRandRange(0.92f, 1.06f));
			++FootstepsPlayed;
		}
	}
}

void AGTAIndiaOpeningSequence::SetStage(EStage NewStage)
{
	if (NewStage == Stage)
	{
		return;
	}

	Stage = NewStage;

	const TCHAR* Name = TEXT("?");
	switch (Stage)
	{
	case EStage::Waiting: Name = TEXT("waiting"); break;
	case EStage::Arrival: Name = TEXT("arrival"); break;
	case EStage::Doors: Name = TEXT("doors"); break;
	case EStage::Drag: Name = TEXT("drag"); break;
	case EStage::Insult: Name = TEXT("insult"); break;
	case EStage::Load: Name = TEXT("load"); break;
	case EStage::Departure: Name = TEXT("departure"); break;
	case EStage::Recovery: Name = TEXT("recovery"); break;
	case EStage::Done: Name = TEXT("done"); break;
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening: %.1f s -> stage %s"), Elapsed, Name);
}

void AGTAIndiaOpeningSequence::FinishSequence()
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	bPlaying = false;

	AGTAIndiaPlayerCharacter* Rambo = Player.Get();
	APlayerController* PC = PlayerController.Get();

	if (Rambo)
	{
		if (UCharacterMovementComponent* Movement = Rambo->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
		if (UGTAIndiaPrimitiveBodyComponent* Body = Rambo->GetBody())
		{
			Body->ReleasePose();
			Body->SetLocomotionSpeed(0.f);
		}
		Rambo->SetActorRotation(FRotator::ZeroRotator);
	}

	if (Rambo && PC)
	{
		PC->SetViewTargetWithBlend(Rambo, 1.4f);
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		Rambo->EnableInput(PC);
	}

	if (Cinematic.IsValid())
	{
		Cinematic->EndCinematic();
		Cinematic->SetObjective(ObjectiveText);
		Cinematic->ClearSubtitle();
	}

	if (CinematicCamera)
	{
		CinematicCamera->Destroy();
		CinematicCamera = nullptr;
	}

	if (PausedTraffic.IsValid() && bTrafficPaused)
	{
		PausedTraffic->SetActorTickEnabled(true);
		bTrafficPaused = false;
	}

	// The officers and their car have driven off; the tap and bucket stay. The occupants go first,
	// while the car they are attached to still exists, so nobody is left orphaned in the street.
	if (Driver)
	{
		Driver->Destroy();
		Driver = nullptr;
	}
	if (ConstableA)
	{
		ConstableA->Destroy();
		ConstableA = nullptr;
	}
	if (ConstableB)
	{
		ConstableB->Destroy();
		ConstableB = nullptr;
	}
	if (Inspector)
	{
		Inspector->Destroy();
		Inspector = nullptr;
	}
	if (EngineAudio)
	{
		EngineAudio->Stop();
		EngineAudio = nullptr;
	}
	if (SirenAudio)
	{
		SirenAudio->Stop();
		SirenAudio = nullptr;
	}

	if (PoliceCar)
	{
		PoliceCar->Destroy();
		PoliceCar = nullptr;
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening audio: %d cues and %d footsteps fired of %d sounds"),
		PlayedCues.Num(), FootstepsPlayed, Sounds.Num());

	SetStage(EStage::Done);

	UE_LOG(LogTemp, Log, TEXT("GTAIndia opening: finished after %.1f s; control handed to the player at %s"),
		Elapsed, Rambo ? *Rambo->GetActorLocation().ToCompactString() : TEXT("none"));
}

void AGTAIndiaOpeningSequence::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFinished || !bPlayOnBeginPlay)
	{
		return;
	}

	if (!bPlaying)
	{
		StartupWait += DeltaSeconds;
		if (StartupWait > 25.f)
		{
			UE_LOG(LogTemp, Error, TEXT("GTAIndia opening: no player pawn after %.0f s; giving up"), StartupWait);
			bFinished = true;
			return;
		}

		StartSequence();
		return;
	}

	Elapsed += DeltaSeconds;

	UpdateCar(DeltaSeconds);
	UpdateCast(DeltaSeconds);
	UpdateRambo(DeltaSeconds);
	UpdateCamera();
	UpdateSubtitles();
	UpdateTitleCard();
	UpdateAudio(DeltaSeconds);

	// Beats, for the log and for the test.
	if (Elapsed < ArrivalEnd)
	{
		SetStage(EStage::Arrival);
	}
	else if (Elapsed < DragStart)
	{
		SetStage(EStage::Doors);
	}
	else if (Elapsed < InsultStart)
	{
		SetStage(EStage::Drag);
	}
	else if (Elapsed < InsultEnd)
	{
		SetStage(EStage::Insult);
	}
	else if (Elapsed < DepartureStart)
	{
		SetStage(EStage::Load);
	}
	else if (Elapsed < RecoveryStart)
	{
		SetStage(EStage::Departure);
	}
	else
	{
		SetStage(EStage::Recovery);
	}

	if (Elapsed >= SequenceSeconds)
	{
		FinishSequence();
	}
}
