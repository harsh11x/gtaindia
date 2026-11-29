// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaStoryTypes.h"
#include "GTAIndiaOpeningSequence.generated.h"

class ACameraActor;
class AGTAIndiaPlayerCharacter;
class AGTAIndiaPoliceBolero;
class AGTAIndiaStoryCharacter;
class AGTAIndiaTrafficManager;
class UAudioComponent;
class UGTAIndiaCinematicSubsystem;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/** One spoken line and the second it starts. */
USTRUCT()
struct FGTAIndiaOpeningLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Line")
	float Time = 0.f;

	UPROPERTY(EditAnywhere, Category = "Line")
	FString Speaker;

	UPROPERTY(EditAnywhere, Category = "Line")
	FString Line;

	/** English gloss or translation, shown under the line. */
	UPROPERTY(EditAnywhere, Category = "Line")
	FString Gloss;
};

/**
 * One camera set-up. Keys with the same Shot number blend into each other (a slow move); a new Shot
 * number is a hard cut. Positions are metres relative to the sequence anchor, with Z above ground.
 */
USTRUCT()
struct FGTAIndiaCameraKey
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Camera")
	float Time = 0.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	int32 Shot = 0;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector LocationM = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector TargetM = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float FieldOfView = 45.f;
};

/**
 * One sound in the scene: a clip, the second it starts and the thing it comes out of.
 *
 * The clips are ours, synthesised from noise and sine waves by Content/Python/make_story_audio.py,
 * so nothing here is licensed from anywhere (docs/ASSET_LICENSES.md). The two beds (engine, siren)
 * carry no start time: the scene starts them with the car and drives their gain from the car's
 * speed and distance. A negative Time marks a cue the scene fires by hand rather than on the
 * clock, which is what the footsteps are.
 */
USTRUCT()
struct FGTAIndiaOpeningSound
{
	GENERATED_BODY()

	/** Unique name, also the tag in the log line when it fires. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	FName Cue;

	UPROPERTY(EditAnywhere, Category = "Sound")
	FString AssetPath;

	/** Second the clip starts. Negative means it is not on the clock. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	float Time = 0.f;

	/** car, street, inspector, rambo, bucket. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	FName Anchor = FName(TEXT("car"));

	UPROPERTY(EditAnywhere, Category = "Sound")
	float Volume = 1.f;

	/** True for a bed the scene starts, loops and stops itself. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	bool bLoop = false;
};

/**
 * The opening scene of the story: Rambo, 23, is dumped out of a police SUV on a Navi Mumbai street.
 *
 * One actor drives the whole scene from a clock, so there is no level sequence asset to keep in sync
 * and every beat is a number in git:
 *
 *   0.0  the camera is on the road, inches from Rambo's face; he is face down in the gutter
 *   0.0  the patrol SUV arrives, brakes, the roof bar starts flashing
 *   6.5  the left doors open
 *   7.6  two constables step out, haul him to the car and throw him back into the lane
 *  12.6  the inspector steps out, stands over him, spits and delivers the line
 *  19.4  the doors close and the SUV pulls away
 *  26.0  Rambo pushes himself up and limps to a tap and bucket at the kerb
 *  34.0  he washes his face
 *  38.0  the camera blends back to the player and control is handed over
 *
 * The cast are primitive bodies (no skeletal mesh exists yet, D22): the police car is
 * AGTAIndiaPoliceBolero, the three officers are AGTAIndiaStoryCharacter and Rambo is the player pawn
 * itself, so the body the player keeps after the scene is the one that was thrown on the road.
 *
 * The street must run along +X under this actor, which is how the bazaar spine is laid out.
 */
UCLASS()
class GTAINDIAMISSIONS_API AGTAIndiaOpeningSequence : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaOpeningSequence();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Opening")
	bool IsPlaying() const { return bPlaying; }

	UFUNCTION(BlueprintPure, Category = "Opening")
	float GetElapsedSeconds() const { return Elapsed; }

	UFUNCTION(BlueprintPure, Category = "Opening")
	bool IsFinished() const { return bFinished; }

	/** Total length of the scene, seconds. */
	static constexpr float SequenceSeconds = 38.f;

	/** The inspector's line, exactly as written, so a test can guard it against edits. */
	static FString GetSignatureLine();

	/** Default dialogue, also used by the automation test without a world. */
	static void MakeDefaultLines(TArray<FGTAIndiaOpeningLine>& OutLines);

	/** Default camera set-ups. */
	static void MakeDefaultCameraKeys(TArray<FGTAIndiaCameraKey>& OutKeys);

	/** Default sound cue table, also used by the automation test without a world. */
	static void MakeDefaultSounds(TArray<FGTAIndiaOpeningSound>& OutSounds);

	/**
	 * Structural check of a schedule: lines ordered and inside the scene, camera keys ordered and
	 * sane, and the signature line present. Returns false and fills OutError when it is not.
	 */
	static bool ValidateSchedule(const TArray<FGTAIndiaOpeningLine>& InLines,
		const TArray<FGTAIndiaCameraKey>& InKeys, float InSequenceSeconds, FString& OutError);

	/**
	 * Structural check of the sound table: every cue named and unique, one-shots inside the scene and
	 * in order, both beds present, the footsteps present and off the clock. Empty paths would give a
	 * silent mix, so they are a failure too.
	 */
	static bool ValidateSoundSchedule(const TArray<FGTAIndiaOpeningSound>& InSounds,
		float InSequenceSeconds, FString& OutError);

protected:
	/** Plays the scene once when the level starts. */
	UPROPERTY(EditAnywhere, Category = "Opening")
	bool bPlayOnBeginPlay = true;

	/** With -NoOpening on the command line the scene is skipped and the player just starts. */
	UPROPERTY(EditAnywhere, Category = "Opening")
	bool bAllowCommandLineSkip = true;

	UPROPERTY(EditAnywhere, Category = "Opening|Text")
	FText TitleCard;

	UPROPERTY(EditAnywhere, Category = "Opening|Text")
	FText TitleCardSubtitle;

	/** Objective shown once the player has control. */
	UPROPERTY(EditAnywhere, Category = "Opening|Text")
	FText ObjectiveText;

	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float CarStartXM = -62.f;

	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float CarStopXM = -7.6f;

	/** Which side of the centre line the SUV stops on, metres (positive = to Rambo's right). */
	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float CarLaneYM = 3.f;

	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float RamboStartXM = -0.4f;

	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float RamboStartYM = -0.7f;

	/** Tap and bucket at the kerb, metres from the anchor. */
	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float BucketXM = 2.6f;

	UPROPERTY(EditAnywhere, Category = "Opening|Layout")
	float BucketYM = -13.2f;

	/** Dialogue and camera work, editable in the Details panel. */
	UPROPERTY(EditAnywhere, Category = "Opening|Script")
	TArray<FGTAIndiaOpeningLine> Lines;

	UPROPERTY(EditAnywhere, Category = "Opening|Script")
	TArray<FGTAIndiaCameraKey> CameraKeys;

	/** The mix, editable in the Details panel. */
	UPROPERTY(EditAnywhere, Category = "Opening|Sound")
	TArray<FGTAIndiaOpeningSound> Sounds;

private:
	enum class EStage : uint8
	{
		Waiting,
		Arrival,
		Doors,
		Drag,
		Insult,
		Load,
		Departure,
		Recovery,
		Done
	};

	void StartSequence();
	void SpawnCast();
	void SpawnProps();
	void UpdateCar(float DeltaSeconds);
	void UpdateCast(float DeltaSeconds);
	void UpdateRambo(float DeltaSeconds);
	void UpdateCamera();
	void UpdateSubtitles();
	void UpdateTitleCard();

	/** Loads the clips named in Sounds; missing ones only warn, the scene still plays. */
	void LoadSounds();

	/** Starts the engine and siren beds on the car. */
	void StartCarAudio();

	/** Per-frame mix: cue table, beds, footsteps. Runs after the stage machine has moved. */
	void UpdateAudio(float DeltaSeconds);

	void PlayCue(FName Cue, const FVector& Location, float Pitch = 1.f);

	/** Where an anchor name points this frame (the car moves, the men walk). */
	FVector AnchorLocation(FName Anchor) const;

	/** One man and the ground he has covered since his last footstep. */
	struct FFootstepTrack
	{
		TWeakObjectPtr<AActor> Walker;
		FVector LastFeet = FVector::ZeroVector;
		float CarriedCm = 0.f;
	};

	/** Everyone whose steps should be heard, refreshed when the cast spawns. */
	TArray<FFootstepTrack> FootstepTracks;

	void FinishSequence();
	void SetStage(EStage NewStage);

	/** World point from metres relative to this actor, Z measured from the road surface. */
	FVector At(float XM, float YM, float ZCm) const;

	/** Same, for a whole vector in metres. */
	FVector AtM(const FVector& Metres) const;

	/** Ground height at a world XY, by trace; falls back to the anchor's road level. */
	float FindGroundZAt(const FVector& WorldLocation) const;

	void PlacePlayerFeet(const FVector& FeetWorld);
	void WalkTo(AGTAIndiaStoryCharacter* Actor, const FVector& TargetFeet, float SpeedCmS, float DeltaSeconds);

	/**
	 * Puts an officer in one of the SUV's four seats: attached to the car so he rides with it, out of
	 * his walking pose and into the seated one. Visible from then on, through the glass.
	 */
	void SeatOccupant(AGTAIndiaStoryCharacter* Officer, int32 Seat);

	/** Takes an officer off his seat and stands him at a world point, pose back under locomotion. */
	void UnseatOccupant(AGTAIndiaStoryCharacter* Officer, const FVector& FeetWorld);

	static float SmoothStep(float Alpha);

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> PropsRoot;

	UPROPERTY()
	TObjectPtr<AGTAIndiaPoliceBolero> PoliceCar;

	UPROPERTY()
	TObjectPtr<AGTAIndiaStoryCharacter> ConstableA;

	UPROPERTY()
	TObjectPtr<AGTAIndiaStoryCharacter> ConstableB;

	UPROPERTY()
	TObjectPtr<AGTAIndiaStoryCharacter> Inspector;

	/** The fourth man: front right, hands on the wheel. He never leaves the cab. */
	UPROPERTY()
	TObjectPtr<AGTAIndiaStoryCharacter> Driver;

	UPROPERTY()
	TObjectPtr<ACameraActor> CinematicCamera;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PropParts;

	/** Clips by cue name, loaded once when the scene starts. */
	UPROPERTY()
	TMap<FName, TObjectPtr<USoundBase>> LoadedSounds;

	/** The two beds, attached to the car so they travel with it. */
	UPROPERTY()
	TObjectPtr<UAudioComponent> EngineAudio;

	UPROPERTY()
	TObjectPtr<UAudioComponent> SirenAudio;

	TWeakObjectPtr<UGTAIndiaCinematicSubsystem> Cinematic;
	TWeakObjectPtr<AGTAIndiaPlayerCharacter> Player;
	TWeakObjectPtr<AGTAIndiaTrafficManager> PausedTraffic;
	TWeakObjectPtr<class APlayerController> PlayerController;

	EStage Stage = EStage::Waiting;
	bool bPlaying = false;
	bool bFinished = false;
	bool bCastSpawned = false;
	bool bPropsSpawned = false;
	bool bConstablesOut = false;
	bool bInspectorOut = false;
	bool bSpitDone = false;
	bool bCarDeparted = false;
	bool bTrafficPaused = false;
	float StartupWait = 0.f;
	float Elapsed = 0.f;
	float GroundZ = 15.f;
	float PreviousCarX = 0.f;
	/** Car speed this frame, cm/s, from UpdateCar. */
	float CarSpeedCmS = 0.f;
	/** Seconds since each bed was last cued, for the restart guard on non-looping waves. */
	float EngineCueSeconds = 0.f;
	float SirenCueSeconds = 0.f;
	int32 FootstepsPlayed = 0;
	TSet<FName> PlayedCues;
	int32 ActiveLine = INDEX_NONE;
	EGTAIndiaBodyPose RamboPose = EGTAIndiaBodyPose::Lying;
};
