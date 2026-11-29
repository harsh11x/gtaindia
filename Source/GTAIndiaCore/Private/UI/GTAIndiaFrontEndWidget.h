// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SlateDelegates.h"
#include "Misc/Attribute.h"
#include "Widgets/SCompoundWidget.h"
#include "Types/SlateEnums.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/SlateBrush.h"
#include "GTAIndiaSaveGame.h"

class APlayerController;
class SVerticalBox;
class SWidgetSwitcher;
class UGTAIndiaSaveSubsystem;

/**
 * The whole front end in C++ Slate: welcome, main menu, new game, load game, settings, credits.
 *
 * Built in code rather than UMG so there are no WidgetBlueprint assets to keep in sync, and so
 * layout, copy and colours are reviewable in git. U12 will restyle it with Common UI; the screen
 * flow and data (settings, save slots) stay as they are.
 */
class SGTAIndiaFrontEnd : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGTAIndiaFrontEnd) {}
		/** Controller used to travel between levels and to quit. */
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, OwningController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class EScreen : uint8
	{
		Welcome = 0,
		MainMenu,
		NewGame,
		LoadGame,
		Settings,
		Credits
	};

	void ShowScreen(EScreen Screen);

	/** Loads /Game/UI/Art textures (imported by Content/Python/import_ui_art.py) once. */
	void LoadArt();

	/** Full-screen key art for the current screen; null when the art is missing. */
	const FSlateBrush* GetBackgroundBrush() const;

	TSharedRef<SWidget> BuildBrandPanel();
	TSharedRef<SWidget> BuildFooter();
	TSharedRef<SWidget> BuildScreenFrame(const FText& Title, const FText& Subtitle, TSharedRef<SWidget> Content);

	TSharedRef<SWidget> BuildWelcomeScreen();
	TSharedRef<SWidget> BuildMainMenuScreen();
	TSharedRef<SWidget> BuildNewGameScreen();
	TSharedRef<SWidget> BuildLoadGameScreen();
	TSharedRef<SWidget> BuildSettingsScreen();
	TSharedRef<SWidget> BuildCreditsScreen();

	TSharedRef<SWidget> BuildMenuButton(const FText& Label, FOnClicked OnClicked);
	TSharedRef<SWidget> BuildChoiceButton(const FText& Label, FOnClicked OnClicked, TAttribute<FSlateColor> Color);
	TSharedRef<SWidget> BuildBackButton();
	TSharedRef<SWidget> BuildSliderRow(const FText& Label, TAttribute<float> Value, FOnFloatValueChanged OnChanged, float Min, float Max, FText MinLabel, FText MaxLabel);

	FReply HandleContinue();
	FReply HandleNewGamePage();
	FReply HandleLoadGamePage();
	FReply HandleSettingsPage();
	FReply HandleCreditsPage();
	FReply HandleStartChapter();
	FReply HandleLoadSlot(int32 SlotIndex);
	FReply HandleDeleteSlot(int32 SlotIndex);
	FReply HandleQuit();
	FReply HandleBack();
	FReply HandleWindowMode(int32 Mode);
	FReply HandleApplySettings();

	bool HasAnySave() const;
	bool IsSlotOccupied(int32 SlotIndex) const;
	FText GetSlotSummary(int32 SlotIndex) const;

	float GetSensitivity() const;
	void SetSensitivity(float Value);
	float GetResolutionScale() const;
	void SetResolutionScale(float Value);
	ECheckBoxState GetInvertYState() const;
	void OnInvertYChanged(ECheckBoxState State);
	ECheckBoxState GetShowCrosshairState() const;
	void OnShowCrosshairChanged(ECheckBoxState State);
	ECheckBoxState GetVSyncState() const;
	void OnVSyncChanged(ECheckBoxState State);

	FLinearColor GetWindowModeColor(int32 Mode) const;
	FLinearColor GetDifficultyColor(EGTAIndiaDifficulty Difficulty) const;

	UGTAIndiaSaveSubsystem* GetSaveSubsystem() const;
	void StartLevel(const FString& MapName) const;

	TWeakObjectPtr<APlayerController> OwningController;
	TSharedPtr<SWidgetSwitcher> ScreenSwitcher;

	/** Slot rows on the Load Game page, rebuilt whenever the page is shown. */
	TSharedPtr<SVerticalBox> LoadSlotList;
	void RebuildLoadSlotRows();

	EScreen CurrentScreen = EScreen::Welcome;
	EGTAIndiaDifficulty SelectedDifficulty = EGTAIndiaDifficulty::Normal;

	FSlateColorBrush BackgroundBrush = FSlateColorBrush(FLinearColor(0.031f, 0.039f, 0.051f, 1.f));
	FSlateColorBrush PanelBrush = FSlateColorBrush(FLinearColor(0.055f, 0.066f, 0.082f, 0.88f));
	FSlateColorBrush AccentBrush = FSlateColorBrush(FLinearColor(0.925f, 0.639f, 0.243f, 1.f));

	/** Dark wash over the key art: art visible, text readable. */
	FSlateColorBrush ScrimBrush = FSlateColorBrush(FLinearColor(0.008f, 0.012f, 0.018f, 0.42f));

	/** Left column the brand text sits in, so the title never fights the art. */
	FSlateColorBrush BrandPanelBrush = FSlateColorBrush(FLinearColor(0.012f, 0.016f, 0.022f, 0.62f));

	/** One brush per EScreen index, in enum order (Welcome, MainMenu, NewGame, Load, Settings, Credits). */
	TArray<TSharedPtr<FSlateBrush>> ArtBrushes;
};
