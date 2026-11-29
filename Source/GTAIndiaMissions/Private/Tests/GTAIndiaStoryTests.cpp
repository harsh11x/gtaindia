// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GTAIndiaOpeningSequence.h"
#include "GTAIndiaPoliceBolero.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaOpeningScheduleTest, "GTAIndia.Story.OpeningSchedule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaOpeningScheduleTest::RunTest(const FString& Parameters)
{
	TArray<FGTAIndiaOpeningLine> Lines;
	TArray<FGTAIndiaCameraKey> Keys;
	AGTAIndiaOpeningSequence::MakeDefaultLines(Lines);
	AGTAIndiaOpeningSequence::MakeDefaultCameraKeys(Keys);

	FString Error;
	TestTrue(TEXT("the shipped schedule is valid"), AGTAIndiaOpeningSequence::ValidateSchedule(Lines, Keys,
		AGTAIndiaOpeningSequence::SequenceSeconds, Error));

	if (!Error.IsEmpty())
	{
		AddError(FString::Printf(TEXT("schedule error: %s"), *Error));
	}

	// The scene is 38 s and the inspector's line is the one the brief asked for, verbatim.
	TestEqual(TEXT("scene length"), AGTAIndiaOpeningSequence::SequenceSeconds, 38.f);
	TestEqual(TEXT("four spoken lines"), Lines.Num(), 4);
	TestEqual(TEXT("the signature line is guarded"), AGTAIndiaOpeningSequence::GetSignatureLine(),
		FString(TEXT("Gandi naali ka keeda saala.")));

	bool bFoundSignature = false;
	for (const FGTAIndiaOpeningLine& Line : Lines)
	{
		if (Line.Line == AGTAIndiaOpeningSequence::GetSignatureLine())
		{
			bFoundSignature = true;
			TestEqual(TEXT("the inspector says it"), Line.Speaker, FString(TEXT("INSPECTOR")));
			TestTrue(TEXT("it is spoken after he steps out"), Line.Time > 12.f);
			TestTrue(TEXT("it has an English gloss"), !Line.Gloss.IsEmpty());
		}
	}
	TestTrue(TEXT("the inspector's insult is in the schedule"), bFoundSignature);
	TestTrue(TEXT("Rambo gets the last line"), Lines.Last().Speaker == FString(TEXT("RAMBO")));

	// Camera work: at least eight set-ups, every one with a lens and a target away from the lens.
	TestTrue(TEXT("at least eight camera keys"), Keys.Num() >= 8);
	int32 Shots = 0;
	for (int32 Index = 0; Index < Keys.Num(); ++Index)
	{
		if (Index == 0 || Keys[Index].Shot != Keys[Index - 1].Shot)
		{
			++Shots;
		}
	}
	TestTrue(TEXT("the scene is cut into several shots"), Shots >= 8);
	TestTrue(TEXT("the first shot is a close-up"), Keys[0].FieldOfView < 45.f);

	// Negative checks: a schedule that skips the insult, reorders, or overruns must be rejected.
	TArray<FGTAIndiaOpeningLine> Missing;
	AGTAIndiaOpeningSequence::MakeDefaultLines(Missing);
	Missing.RemoveAt(1);
	TestFalse(TEXT("a schedule without the insult is rejected"),
		AGTAIndiaOpeningSequence::ValidateSchedule(Missing, Keys, 38.f, Error));

	TArray<FGTAIndiaOpeningLine> Reordered;
	AGTAIndiaOpeningSequence::MakeDefaultLines(Reordered);
	Reordered[2].Time = 1.f;
	TestFalse(TEXT("a line out of order is rejected"),
		AGTAIndiaOpeningSequence::ValidateSchedule(Reordered, Keys, 38.f, Error));

	TestFalse(TEXT("a line past the end is rejected"),
		AGTAIndiaOpeningSequence::ValidateSchedule(Lines, Keys, 10.f, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaOpeningAudioTest, "GTAIndia.Story.OpeningAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaOpeningAudioTest::RunTest(const FString& Parameters)
{
	TArray<FGTAIndiaOpeningSound> Sounds;
	AGTAIndiaOpeningSequence::MakeDefaultSounds(Sounds);

	FString Error;
	TestTrue(TEXT("the shipped sound table is valid"),
		AGTAIndiaOpeningSequence::ValidateSoundSchedule(Sounds, AGTAIndiaOpeningSequence::SequenceSeconds, Error));

	if (!Error.IsEmpty())
	{
		AddError(FString::Printf(TEXT("sound table error: %s"), *Error));
	}

	// The brief: siren and engine for the car, doors, the scuffle and the throw, the spit,
	// footsteps and the bucket. Every one of them has to be in the table.
	const FName Wanted[] = {FName(TEXT("Siren")), FName(TEXT("Engine")), FName(TEXT("DoorOpen")),
		FName(TEXT("Scuffle")), FName(TEXT("BodyFall")), FName(TEXT("Spit")),
		FName(TEXT("DoorClose")), FName(TEXT("Footstep")), FName(TEXT("BucketSplash"))};
	for (const FName& Cue : Wanted)
	{
		const FGTAIndiaOpeningSound* Found = Sounds.FindByPredicate(
			[&Cue](const FGTAIndiaOpeningSound& Sound) { return Sound.Cue == Cue; });
		TestNotNull(FString::Printf(TEXT("%s has a cue"), *Cue.ToString()), Found);
		if (Found)
		{
			TestTrue(FString::Printf(TEXT("%s loads a clip"), *Cue.ToString()),
				Found->AssetPath.StartsWith(TEXT("/Game/Audio/Story/")));
		}
	}

	// Two beds that outlast the scene, seven one-shots on the beat, footsteps off the clock.
	int32 Beds = 0;
	for (const FGTAIndiaOpeningSound& Sound : Sounds)
	{
		Beds += Sound.bLoop ? 1 : 0;
	}
	TestEqual(TEXT("two looping beds"), Beds, 2);
	TestEqual(TEXT("nine sounds in the mix"), Sounds.Num(), 9);

	// Negative checks: a missing bed, a cue past the end and a duplicate must all be rejected.
	TArray<FGTAIndiaOpeningSound> NoSiren = Sounds;
	NoSiren.RemoveAll([](const FGTAIndiaOpeningSound& Sound) { return Sound.Cue == FName(TEXT("Siren")); });
	TestFalse(TEXT("a mix without the siren is rejected"),
		AGTAIndiaOpeningSequence::ValidateSoundSchedule(NoSiren, 38.f, Error));

	TArray<FGTAIndiaOpeningSound> Late = Sounds;
	Late.Last().Time = 39.f;
	TestFalse(TEXT("a cue past the end is rejected"),
		AGTAIndiaOpeningSequence::ValidateSoundSchedule(Late, 38.f, Error));

	TArray<FGTAIndiaOpeningSound> Twice = Sounds;
	Twice.Add(Sounds[0]);
	TestFalse(TEXT("a duplicate cue is rejected"),
		AGTAIndiaOpeningSequence::ValidateSoundSchedule(Twice, 38.f, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaPoliceBoleroTest, "GTAIndia.Story.PoliceBolero",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaPoliceBoleroTest::RunTest(const FString& Parameters)
{
	// A tall, narrow utility SUV: the proportions are what make it read as a police jeep.
	TestEqual(TEXT("length"), AGTAIndiaPoliceBolero::GetLengthCm(), 416.f);
	TestEqual(TEXT("width"), AGTAIndiaPoliceBolero::GetWidthCm(), 172.f);
	TestEqual(TEXT("roof height"), AGTAIndiaPoliceBolero::GetHeightCm(), 196.f);
	TestTrue(TEXT("it is taller than it is wide"), AGTAIndiaPoliceBolero::GetHeightCm() > AGTAIndiaPoliceBolero::GetWidthCm());
	TestEqual(TEXT("paint material key"), AGTAIndiaPoliceBolero::GetBodyPaintMaterial(), FName(TEXT("M_BoleroBody")));

	// Four seats inside the shell: driver and inspector up front, two constables behind them.
	const float HalfLength = AGTAIndiaPoliceBolero::GetLengthCm() * 0.5f;
	const float HalfWidth = AGTAIndiaPoliceBolero::GetWidthCm() * 0.5f;
	for (int32 Seat = 0; Seat < 4; ++Seat)
	{
		const FVector Offset = AGTAIndiaPoliceBolero::GetSeatOffsetCm(Seat);
		TestTrue(FString::Printf(TEXT("seat %d is inside the body length"), Seat), FMath::Abs(Offset.X) < HalfLength);
		TestTrue(FString::Printf(TEXT("seat %d is inside the body width"), Seat), FMath::Abs(Offset.Y) < HalfWidth);
	}

	// Right-hand drive: the driver is on the right, the inspector beside him on the left.
	TestTrue(TEXT("driver sits on the right"), AGTAIndiaPoliceBolero::GetSeatOffsetCm(0).Y > 0.f);
	TestTrue(TEXT("inspector sits on the left"), AGTAIndiaPoliceBolero::GetSeatOffsetCm(1).Y < 0.f);
	TestTrue(TEXT("constables sit behind the front row"),
		AGTAIndiaPoliceBolero::GetSeatOffsetCm(2).X < AGTAIndiaPoliceBolero::GetSeatOffsetCm(0).X);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
