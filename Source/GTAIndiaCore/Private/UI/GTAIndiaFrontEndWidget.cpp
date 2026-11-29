// Copyright (c) Chowk Interactive. All rights reserved.

#include "UI/GTAIndiaFrontEndWidget.h"

#include "GTAIndiaBranding.h"
#include "GTAIndiaFrontEndSettings.h"
#include "GTAIndiaGameUserSettings.h"
#include "GTAIndiaSaveSubsystem.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericWindow.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "GTAIndiaFrontEnd"

namespace
{
	const FLinearColor ColorText(0.949f, 0.937f, 0.902f, 1.f);
	const FLinearColor ColorMuted(0.541f, 0.596f, 0.663f, 1.f);
	const FLinearColor ColorAccent(0.925f, 0.639f, 0.243f, 1.f);
	const FLinearColor ColorButton(0.096f, 0.114f, 0.137f, 1.f);
	const FLinearColor ColorButtonHover(0.153f, 0.18f, 0.212f, 1.f);
	const FLinearColor ColorDanger(0.78f, 0.32f, 0.27f, 1.f);

	FSlateFontInfo TitleFont()
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 62);
	}

	FSlateFontInfo HeadingFont()
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 25);
	}

	FSlateFontInfo ButtonFont()
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 15);
	}

	FSlateFontInfo BodyFont()
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 15);
	}

	FSlateFontInfo SmallFont()
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12);
	}

	const FText FictionNotice = LOCTEXT(
		"FictionNotice",
		"A work of fiction. Every city, brand, gang, official and person in this game is invented. "
		"No real place, organisation or belief is depicted as a villain.");
}

void SGTAIndiaFrontEnd::Construct(const FArguments& InArgs)
{
	OwningController = InArgs._OwningController;

	LoadArt();

	ChildSlot
	[
		SNew(SOverlay)

		// Backdrop: flat near-black under the art, so the menu reads the same if art fails to load.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(&BackgroundBrush)
			.Padding(0.f)
		]

		// Full-screen key art for the current screen, cropped to fill.
		+ SOverlay::Slot()
		[
			SNew(SImage)
			.Image(this, &SGTAIndiaFrontEnd::GetBackgroundBrush)
			.Visibility(EVisibility::HitTestInvisible)
		]

		// Scrim: keeps white text readable over a bright sky without hiding the art.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(&ScrimBrush)
			.Padding(0.f)
			.Visibility(EVisibility::HitTestInvisible)
		]

		// Brand panel on the left, screens on the right.
		+ SOverlay::Slot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(0.42f)
			[
				BuildBrandPanel()
			]
			+ SHorizontalBox::Slot()
			.FillWidth(0.58f)
			.VAlign(VAlign_Center)
			.Padding(FMargin(24.f, 60.f, 72.f, 60.f))
			[
				SAssignNew(ScreenSwitcher, SWidgetSwitcher)
				+ SWidgetSwitcher::Slot()[ BuildWelcomeScreen() ]
				+ SWidgetSwitcher::Slot()[ BuildMainMenuScreen() ]
				+ SWidgetSwitcher::Slot()[ BuildNewGameScreen() ]
				+ SWidgetSwitcher::Slot()[ BuildLoadGameScreen() ]
				+ SWidgetSwitcher::Slot()[ BuildSettingsScreen() ]
				+ SWidgetSwitcher::Slot()[ BuildCreditsScreen() ]
			]
		]

		// Footer with control hints.
		+ SOverlay::Slot()
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(56.f, 0.f, 56.f, 26.f))
		[
			BuildFooter()
		]
	];

	ShowScreen(EScreen::Welcome);
}

void SGTAIndiaFrontEnd::LoadArt()
{
	auto MakeBrush = [](const TCHAR* AssetPath) -> TSharedPtr<FSlateBrush>
	{
		UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, AssetPath);
		if (!Texture)
		{
			UE_LOG(LogTemp, Warning, TEXT("GTAIndia: menu art %s not found; falling back to the flat backdrop"), AssetPath);
			return nullptr;
		}

		TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
		Brush->DrawAs = ESlateBrushDrawType::Image;
		Brush->SetResourceObject(Texture);
		Brush->ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
		Brush->Tiling = ESlateBrushTileType::NoTile;
		return Brush;
	};

	const TSharedPtr<FSlateBrush> MainArt = MakeBrush(TEXT("/Game/UI/Art/T_MenuMain"));

	ArtBrushes.SetNum(6);
	ArtBrushes[static_cast<int32>(EScreen::Welcome)] = MainArt;
	ArtBrushes[static_cast<int32>(EScreen::MainMenu)] = MainArt;
	ArtBrushes[static_cast<int32>(EScreen::NewGame)] = MakeBrush(TEXT("/Game/UI/Art/T_MenuNewGame"));
	ArtBrushes[static_cast<int32>(EScreen::LoadGame)] = MakeBrush(TEXT("/Game/UI/Art/T_MenuLoad"));
	ArtBrushes[static_cast<int32>(EScreen::Settings)] = MakeBrush(TEXT("/Game/UI/Art/T_MenuSettings"));
	ArtBrushes[static_cast<int32>(EScreen::Credits)] = MainArt;
}

const FSlateBrush* SGTAIndiaFrontEnd::GetBackgroundBrush() const
{
	const int32 Index = static_cast<int32>(CurrentScreen);
	return ArtBrushes.IsValidIndex(Index) ? ArtBrushes[Index].Get() : nullptr;
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildBrandPanel()
{
	const UGTAIndiaBrandingSettings* Branding = GetDefault<UGTAIndiaBrandingSettings>();
	const FText Title = Branding ? Branding->GameTitle : FText::FromString(UGTAIndiaBrandingSettings::DefaultCodename());
	const FString Studio = Branding ? Branding->StudioName : FString();
	const UGTAIndiaFrontEndSettings* FrontEnd = GetDefault<UGTAIndiaFrontEndSettings>();

	return SNew(SBorder)
		.BorderImage(&BrandPanelBrush)
		.Padding(FMargin(72.f, 60.f, 24.f, 60.f))
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Studio.ToUpper()))
				.Font(SmallFont())
				.ColorAndOpacity(FSlateColor(ColorMuted))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 10.f, 0.f, 18.f))
			[
				SNew(STextBlock)
				.Text(Title)
				.Font(TitleFont())
				.ColorAndOpacity(FSlateColor(ColorText))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(96.f)
				.HeightOverride(3.f)
				[
					SNew(SBorder)
					.BorderImage(&AccentBrush)
					.Padding(0.f)
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 20.f, 60.f, 0.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FrontEnd ? FrontEnd->Tagline : FString()))
				.Font(BodyFont())
				.ColorAndOpacity(FSlateColor(ColorMuted))
				.AutoWrapText(true)
			]
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildFooter()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(STextBlock)
			.Text(FictionNotice)
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(FLinearColor(ColorMuted.R, ColorMuted.G, ColorMuted.B, 0.75f)))
			.AutoWrapText(true)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(32.f, 0.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("FooterHint", "ESC  back        ENTER  select"))
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildScreenFrame(const FText& Title, const FText& Subtitle, TSharedRef<SWidget> Content)
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(Title)
			.Font(HeadingFont())
			.ColorAndOpacity(FSlateColor(ColorText))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 6.f, 0.f, 28.f))
		[
			SNew(STextBlock)
			.Text(Subtitle)
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
			.AutoWrapText(true)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			Content
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildWelcomeScreen()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("WelcomeKicker", "PROTOTYPE BUILD"))
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorAccent))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 12.f, 0.f, 10.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("WelcomeHeadline", "Welcome to the city."))
			.Font(HeadingFont())
			.ColorAndOpacity(FSlateColor(ColorText))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 0.f, 80.f, 36.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("WelcomeBody",
				"Junction City never quite sleeps. Walk a street, take a car, and see what the night "
				"does to people who owe the wrong man money."))
			.Font(BodyFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
			.AutoWrapText(true)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SButton)
			.OnClicked(FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleBack))
			.ButtonColorAndOpacity(FLinearColor(ColorAccent))
			.ContentPadding(FMargin(30.f, 15.f))
			[
				SNew(STextBlock)
				.Text(LOCTEXT("WelcomeContinue", "PRESS ANY KEY OR CLICK TO CONTINUE"))
				.Font(ButtonFont())
				.ColorAndOpacity(FSlateColor(FLinearColor(0.05f, 0.06f, 0.07f, 1.f)))
			]
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildMainMenuScreen()
{
	return BuildScreenFrame(
		LOCTEXT("MainMenuTitle", "Main Menu"),
		LOCTEXT("MainMenuSubtitle", "Junction City - a fictional Indian megacity. Prototype 0.0.1."),
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("NewGame", "New Game"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleNewGamePage))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			SNew(SButton)
			.OnClicked(FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleContinue))
			.IsEnabled(this, &SGTAIndiaFrontEnd::HasAnySave)
			.ButtonColorAndOpacity(FLinearColor(ColorButton))
			.ContentPadding(FMargin(28.f, 14.f))
			.HAlign(HAlign_Left)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Continue", "Continue"))
				.Font(ButtonFont())
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(HasAnySave() ? ColorText : ColorMuted); })
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("LoadGame", "Load Game"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleLoadGamePage))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("Settings", "Settings"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleSettingsPage))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("Credits", "Credits"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleCreditsPage))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildMenuButton(LOCTEXT("Quit", "Quit"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleQuit))
		]);
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildNewGameScreen()
{
	const UGTAIndiaFrontEndSettings* FrontEnd = GetDefault<UGTAIndiaFrontEndSettings>();
	const FText Chapter = FText::FromString(FrontEnd ? FrontEnd->ChapterTitle : FString());

	auto DifficultyButton = [this](EGTAIndiaDifficulty Difficulty, const FText& Label)
	{
		return BuildChoiceButton(
			Label,
			FOnClicked::CreateLambda([this, Difficulty]()
			{
				SelectedDifficulty = Difficulty;
				return FReply::Handled();
			}),
			TAttribute<FSlateColor>::CreateLambda([this, Difficulty]() { return FSlateColor(GetDifficultyColor(Difficulty)); }));
	};

	return BuildScreenFrame(
		LOCTEXT("NewGameTitle", "New Game"),
		Chapter,
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Prologue",
				"The docks at Kala Pani have been quiet for a week, which in this city means somebody is "
				"loading something they do not want counted. Your brother's name is on the manifest. "
				"The man holding the manifest does not forgive debts.\n\nThis chapter is a prototype: "
				"walk the greybox block, take the hatchback for a drive, and feel how the controls sit."))
			.Font(BodyFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
			.AutoWrapText(true)
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 26.f, 0.f, 8.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("DifficultyLabel", "DIFFICULTY"))
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 24.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[ DifficultyButton(EGTAIndiaDifficulty::Easy, LOCTEXT("Easy", "Easy")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[ DifficultyButton(EGTAIndiaDifficulty::Normal, LOCTEXT("Normal", "Normal")) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ DifficultyButton(EGTAIndiaDifficulty::Hard, LOCTEXT("Hard", "Hard")) ]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("BeginChapter", "Begin chapter"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleStartChapter))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildBackButton()
		]);
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildLoadGameScreen()
{
	TSharedRef<SWidget> Screen = BuildScreenFrame(
		LOCTEXT("LoadGameTitle", "Load Game"),
		LOCTEXT("LoadGameSubtitle", "Chapter progress is stored per slot. Deleting a slot cannot be undone."),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ SAssignNew(LoadSlotList, SVerticalBox) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))[ BuildBackButton() ]);

	RebuildLoadSlotRows();
	return Screen;
}

void SGTAIndiaFrontEnd::RebuildLoadSlotRows()
{
	if (!LoadSlotList.IsValid())
	{
		return;
	}

	LoadSlotList->ClearChildren();

	for (int32 Index = 0; Index < UGTAIndiaSaveSubsystem::SlotCount; ++Index)
	{
		const bool bOccupied = IsSlotOccupied(Index);

		LoadSlotList->AddSlot()
			.AutoHeight()
			.Padding(FMargin(0.f, 0.f, 0.f, 10.f))
			[
				SNew(SBorder)
				.BorderImage(&PanelBrush)
				.Padding(FMargin(18.f, 14.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("SLOT %d"), Index + 1)))
							.Font(SmallFont())
							.ColorAndOpacity(FSlateColor(bOccupied ? ColorAccent : ColorMuted))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
						[
							SNew(STextBlock)
							.Text(GetSlotSummary(Index))
							.Font(BodyFont())
							.ColorAndOpacity(FSlateColor(bOccupied ? ColorText : ColorMuted))
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(12.f, 0.f, 0.f, 0.f))
					[
						SNew(SButton)
						.OnClicked(FOnClicked::CreateLambda([this, Index]() { return HandleLoadSlot(Index); }))
						.IsEnabled(bOccupied)
						.ContentPadding(FMargin(18.f, 9.f))
						[
							SNew(STextBlock)
							.Text(LOCTEXT("Load", "Load"))
							.Font(ButtonFont())
							.ColorAndOpacity(FSlateColor(ColorText))
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
					[
						SNew(SButton)
						.OnClicked(FOnClicked::CreateLambda([this, Index]() { return HandleDeleteSlot(Index); }))
						.IsEnabled(bOccupied)
						.ContentPadding(FMargin(18.f, 9.f))
						[
							SNew(STextBlock)
							.Text(LOCTEXT("Delete", "Delete"))
							.Font(ButtonFont())
							.ColorAndOpacity(FSlateColor(ColorDanger))
						]
					]
				]
			];
	}

}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildSettingsScreen()
{
	auto WindowModeButton = [this](int32 Mode, const FText& Label)
	{
		return BuildChoiceButton(
			Label,
			FOnClicked::CreateLambda([this, Mode]() { return HandleWindowMode(Mode); }),
			TAttribute<FSlateColor>::CreateLambda([this, Mode]() { return FSlateColor(GetWindowModeColor(Mode)); }));
	};

	return BuildScreenFrame(
		LOCTEXT("SettingsTitle", "Settings"),
		LOCTEXT("SettingsSubtitle", "Changes apply when you press Apply and are kept in GameUserSettings.ini."),
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 6.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("DisplaySection", "DISPLAY"))
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorAccent))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[ WindowModeButton(static_cast<int32>(EWindowMode::Windowed), LOCTEXT("Windowed", "Windowed")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[ WindowModeButton(static_cast<int32>(EWindowMode::WindowedFullscreen), LOCTEXT("Borderless", "Borderless")) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ WindowModeButton(static_cast<int32>(EWindowMode::Fullscreen), LOCTEXT("Fullscreen", "Fullscreen")) ]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildSliderRow(
				LOCTEXT("ScreenScale", "Render scale"),
				TAttribute<float>::CreateLambda([this]() { return GetResolutionScale(); }),
				FOnFloatValueChanged::CreateLambda([this](float Value) { SetResolutionScale(Value); }),
				0.5f, 1.f,
				LOCTEXT("ScaleLow", "50%"),
				LOCTEXT("ScaleHigh", "100%"))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 20.f))
		[
			SNew(SCheckBox)
			.IsChecked(this, &SGTAIndiaFrontEnd::GetVSyncState)
			.OnCheckStateChanged(this, &SGTAIndiaFrontEnd::OnVSyncChanged)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("VSync", "VSync"))
				.Font(BodyFont())
				.ColorAndOpacity(FSlateColor(ColorText))
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 6.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("GameplaySection", "GAMEPLAY"))
			.Font(SmallFont())
			.ColorAndOpacity(FSlateColor(ColorAccent))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildSliderRow(
				LOCTEXT("Sensitivity", "Look sensitivity"),
				TAttribute<float>::CreateLambda([this]() { return GetSensitivity(); }),
				FOnFloatValueChanged::CreateLambda([this](float Value) { SetSensitivity(Value); }),
				0.2f, 3.f,
				LOCTEXT("SensitivityLow", "0.2"),
				LOCTEXT("SensitivityHigh", "3.0"))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			SNew(SCheckBox)
			.IsChecked(this, &SGTAIndiaFrontEnd::GetInvertYState)
			.OnCheckStateChanged(this, &SGTAIndiaFrontEnd::OnInvertYChanged)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("InvertY", "Invert vertical look"))
				.Font(BodyFont())
				.ColorAndOpacity(FSlateColor(ColorText))
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 24.f))
		[
			SNew(SCheckBox)
			.IsChecked(this, &SGTAIndiaFrontEnd::GetShowCrosshairState)
			.OnCheckStateChanged(this, &SGTAIndiaFrontEnd::OnShowCrosshairChanged)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Crosshair", "Show crosshair"))
				.Font(BodyFont())
				.ColorAndOpacity(FSlateColor(ColorText))
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			BuildMenuButton(LOCTEXT("Apply", "Apply and save"), FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleApplySettings))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildBackButton()
		]);
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildCreditsScreen()
{
	const UGTAIndiaBrandingSettings* Branding = GetDefault<UGTAIndiaBrandingSettings>();
	const FString Studio = Branding ? Branding->StudioName : FString();

	return BuildScreenFrame(
		LOCTEXT("CreditsTitle", "Credits"),
		LOCTEXT("CreditsSubtitle", "Made in public, one small step at a time."),
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(
					TEXT("%s\n\nDesign and code: %s\nEngine: Unreal Engine 5.8 (Epic Games)\n"
						 "Placeholder meshes: engine primitives\nCar simulation: in-house raycast vehicle\n\n"
						 "No third-party game assets, music or text are used. All brands, people and places "
						 "in this prototype are fictional."),
					*Studio, *Studio)))
				.Font(BodyFont())
				.ColorAndOpacity(FSlateColor(ColorMuted))
				.AutoWrapText(true)
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 24.f, 0.f, 0.f))
		[
			BuildBackButton()
		]);
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildMenuButton(const FText& Label, FOnClicked OnClicked)
{
	return SNew(SButton)
		.OnClicked(OnClicked)
		.ButtonColorAndOpacity(FLinearColor(ColorButton))
		.ContentPadding(FMargin(28.f, 14.f))
		.HAlign(HAlign_Left)
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(ButtonFont())
			.ColorAndOpacity(FSlateColor(ColorText))
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildChoiceButton(const FText& Label, FOnClicked OnClicked, TAttribute<FSlateColor> Color)
{
	return SNew(SButton)
		.OnClicked(OnClicked)
		.ButtonColorAndOpacity(Color)
		.ContentPadding(FMargin(20.f, 10.f))
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(ButtonFont())
			.ColorAndOpacity(FSlateColor(ColorText))
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildBackButton()
{
	return SNew(SButton)
		.OnClicked(FOnClicked::CreateSP(this, &SGTAIndiaFrontEnd::HandleBack))
		.ButtonColorAndOpacity(FLinearColor(0.06f, 0.07f, 0.085f, 1.f))
		.ContentPadding(FMargin(22.f, 11.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Back", "Back"))
			.Font(ButtonFont())
			.ColorAndOpacity(FSlateColor(ColorMuted))
		];
}

TSharedRef<SWidget> SGTAIndiaFrontEnd::BuildSliderRow(const FText& Label, TAttribute<float> Value, FOnFloatValueChanged OnChanged, float Min, float Max, FText MinLabel, FText MaxLabel)
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 2.f))
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(BodyFont())
			.ColorAndOpacity(FSlateColor(ColorText))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 10.f, 0.f))
			[
				SNew(STextBlock).Text(MinLabel).Font(SmallFont()).ColorAndOpacity(FSlateColor(ColorMuted))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SSlider)
				.MinValue(Min)
				.MaxValue(Max)
				.Value(Value)
				.OnValueChanged(OnChanged)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f, 0.f, 0.f))
			[
				SNew(STextBlock).Text(MaxLabel).Font(SmallFont()).ColorAndOpacity(FSlateColor(ColorMuted))
			]
		];
}

void SGTAIndiaFrontEnd::ShowScreen(EScreen Screen)
{
	CurrentScreen = Screen;

	if (!ScreenSwitcher.IsValid())
	{
		return;
	}

	// The slot list is refreshed on entry so saves written or deleted elsewhere show up.
	if (Screen == EScreen::LoadGame)
	{
		RebuildLoadSlotRows();
	}

	ScreenSwitcher->SetActiveWidgetIndex(static_cast<int32>(Screen));
}

FReply SGTAIndiaFrontEnd::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (CurrentScreen == EScreen::Welcome)
	{
		ShowScreen(EScreen::MainMenu);
		return FReply::Handled();
	}

	if (InKeyEvent.GetKey() == EKeys::Escape && CurrentScreen != EScreen::MainMenu)
	{
		ShowScreen(EScreen::MainMenu);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply SGTAIndiaFrontEnd::HandleBack()
{
	ShowScreen(EScreen::MainMenu);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleNewGamePage()
{
	ShowScreen(EScreen::NewGame);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleLoadGamePage()
{
	ShowScreen(EScreen::LoadGame);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleSettingsPage()
{
	ShowScreen(EScreen::Settings);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleCreditsPage()
{
	ShowScreen(EScreen::Credits);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleContinue()
{
	if (const UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem())
	{
		const int32 Slot = Saves->FindMostRecentSlot();
		if (Slot != INDEX_NONE)
		{
			return HandleLoadSlot(Slot);
		}
	}
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleLoadSlot(int32 SlotIndex)
{
	const UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem();
	const UGTAIndiaSaveGame* Save = Saves ? Saves->LoadSlot(SlotIndex) : nullptr;
	if (Save && !Save->MapName.IsEmpty())
	{
		StartLevel(Save->MapName);
	}
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleDeleteSlot(int32 SlotIndex)
{
	if (UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem())
	{
		Saves->DeleteSlot(SlotIndex);
	}
	ShowScreen(EScreen::LoadGame);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleStartChapter()
{
	const UGTAIndiaFrontEndSettings* FrontEnd = GetDefault<UGTAIndiaFrontEndSettings>();
	if (!FrontEnd || FrontEnd->FirstMissionMap.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia: New Game has no FirstMissionMap configured"));
		return FReply::Handled();
	}

	if (UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem())
	{
		// Fill a free slot first so starting a new game cannot silently destroy earlier progress.
		const int32 FreeSlot = Saves->FindFirstEmptySlot();
		const int32 TargetSlot = FreeSlot == INDEX_NONE ? 0 : FreeSlot;
		Saves->WriteSlot(TargetSlot, FrontEnd->FirstMissionMap, FrontEnd->ChapterTitle, SelectedDifficulty);
	}

	StartLevel(FrontEnd->FirstMissionMap);
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleQuit()
{
	APlayerController* PC = OwningController.Get();
	if (PC)
	{
		UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
	}
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleWindowMode(int32 Mode)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetFullscreenMode(static_cast<EWindowMode::Type>(Mode));
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
	return FReply::Handled();
}

FReply SGTAIndiaFrontEnd::HandleApplySettings()
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->ApplySettings(false);
		Settings->SaveSettings();
		UE_LOG(LogTemp, Log, TEXT("GTAIndia: settings applied (sensitivity %.2f, invert Y %s, crosshair %s, window %d, scale %.0f%%)"),
			Settings->MouseSensitivity,
			Settings->bInvertLookY ? TEXT("on") : TEXT("off"),
			Settings->bShowCrosshair ? TEXT("on") : TEXT("off"),
			static_cast<int32>(Settings->GetFullscreenMode()),
			Settings->GetResolutionScaleNormalized() * 100.f);
	}
	return FReply::Handled();
}

bool SGTAIndiaFrontEnd::HasAnySave() const
{
	const UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem();
	return Saves && Saves->FindMostRecentSlot() != INDEX_NONE;
}

bool SGTAIndiaFrontEnd::IsSlotOccupied(int32 SlotIndex) const
{
	const UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem();
	return Saves && Saves->DoesSlotExist(SlotIndex);
}

FText SGTAIndiaFrontEnd::GetSlotSummary(int32 SlotIndex) const
{
	const UGTAIndiaSaveSubsystem* Saves = GetSaveSubsystem();
	return Saves ? Saves->GetSlotSummary(SlotIndex) : FText::GetEmpty();
}

float SGTAIndiaFrontEnd::GetSensitivity() const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	return Settings ? Settings->MouseSensitivity : 1.f;
}

void SGTAIndiaFrontEnd::SetSensitivity(float Value)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetMouseSensitivity(Value);
	}
}

float SGTAIndiaFrontEnd::GetResolutionScale() const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	return Settings ? Settings->GetResolutionScaleNormalized() : 1.f;
}

void SGTAIndiaFrontEnd::SetResolutionScale(float Value)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetResolutionScaleNormalized(FMath::Clamp(Value, 0.5f, 1.f));
	}
}

ECheckBoxState SGTAIndiaFrontEnd::GetInvertYState() const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	return (Settings && Settings->bInvertLookY) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SGTAIndiaFrontEnd::OnInvertYChanged(ECheckBoxState State)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetInvertLookY(State == ECheckBoxState::Checked);
	}
}

ECheckBoxState SGTAIndiaFrontEnd::GetShowCrosshairState() const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	return (Settings && Settings->bShowCrosshair) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SGTAIndiaFrontEnd::OnShowCrosshairChanged(ECheckBoxState State)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetShowCrosshair(State == ECheckBoxState::Checked);
	}
}

ECheckBoxState SGTAIndiaFrontEnd::GetVSyncState() const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	return (Settings && Settings->IsVSyncEnabled()) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SGTAIndiaFrontEnd::OnVSyncChanged(ECheckBoxState State)
{
	if (UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Settings->SetVSyncEnabled(State == ECheckBoxState::Checked);
	}
}

FLinearColor SGTAIndiaFrontEnd::GetWindowModeColor(int32 Mode) const
{
	const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get();
	const bool bSelected = Settings && static_cast<int32>(Settings->GetFullscreenMode()) == Mode;
	return bSelected ? ColorAccent : ColorButtonHover;
}

FLinearColor SGTAIndiaFrontEnd::GetDifficultyColor(EGTAIndiaDifficulty Difficulty) const
{
	return Difficulty == SelectedDifficulty ? ColorAccent : ColorButtonHover;
}

UGTAIndiaSaveSubsystem* SGTAIndiaFrontEnd::GetSaveSubsystem() const
{
	const APlayerController* PC = OwningController.Get();
	const UGameInstance* GameInstance = PC ? PC->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGTAIndiaSaveSubsystem>() : nullptr;
}

void SGTAIndiaFrontEnd::StartLevel(const FString& MapName) const
{
	APlayerController* PC = OwningController.Get();
	if (!PC || MapName.IsEmpty())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: front end opening level %s"), *MapName);
	UGameplayStatics::OpenLevel(PC, FName(*MapName), true);
}

#undef LOCTEXT_NAMESPACE
