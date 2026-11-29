// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GTAIndiaCinematicSubsystem.generated.h"

class UWorld;

/**
 * Presentation state that a cutscene and the HUD both need, kept out of either module.
 *
 * The opening sequence lives in GTAIndiaMissions and the HUD in GTAIndiaUI; Core is the only
 * module both may depend on. The sequence writes letterbox, title card and subtitle text here and
 * the HUD reads it once per frame, so neither module has to know the other.
 *
 * The subsystem holds no gameplay rules: it never pauses, damages or moves anything.
 */
UCLASS()
class GTAINDIACORE_API UGTAIndiaCinematicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Subsystem for a world, or null outside a game instance. */
	static UGTAIndiaCinematicSubsystem* Get(const UWorld* World);

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void BeginCinematic();

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void EndCinematic();

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	bool IsCinematicActive() const { return bCinematicActive; }

	/** 0 = no bars, 1 = fully letterboxed. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetLetterbox(float Alpha);

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	float GetLetterboxAlpha() const { return LetterboxAlpha; }

	/** Location card shown at the start of a scene (city, time of day). */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetTitleCard(const FText& InTitle, const FText& InSubtitle, float Alpha);

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetTitleCard() const { return TitleText; }

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetTitleCardSubtitle() const { return TitleSubtitleText; }

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	float GetTitleCardAlpha() const { return TitleAlpha; }

	/** Spoken line: speaker name, the line, and a translation or gloss (may be empty). */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetSubtitle(const FText& InSpeaker, const FText& InLine, const FText& InTranslation);

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void ClearSubtitle();

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetSubtitleSpeaker() const { return SubtitleSpeaker; }

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetSubtitleLine() const { return SubtitleLine; }

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetSubtitleTranslation() const { return SubtitleTranslation; }

	/** One-line objective, drawn under the HUD. Empty hides it. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetObjective(const FText& InObjective);

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	const FText& GetObjective() const { return ObjectiveText; }

	/** Clears every field. Called when the game instance shuts down or a scene restarts. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void Reset();

private:
	bool bCinematicActive = false;
	float LetterboxAlpha = 0.f;
	float TitleAlpha = 0.f;
	FText TitleText;
	FText TitleSubtitleText;
	FText SubtitleSpeaker;
	FText SubtitleLine;
	FText SubtitleTranslation;
	FText ObjectiveText;
};
