// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaGameUserSettings.h"

UGTAIndiaGameUserSettings::UGTAIndiaGameUserSettings()
	: MouseSensitivity(1.f)
	, bInvertLookY(false)
	, bShowCrosshair(true)
{
}

UGTAIndiaGameUserSettings* UGTAIndiaGameUserSettings::Get()
{
	return Cast<UGTAIndiaGameUserSettings>(UGameUserSettings::GetGameUserSettings());
}

float UGTAIndiaGameUserSettings::ClampSensitivity(float Value)
{
	return FMath::Clamp(Value, 0.2f, 3.f);
}

void UGTAIndiaGameUserSettings::SetMouseSensitivity(float Value)
{
	MouseSensitivity = ClampSensitivity(Value);
}

void UGTAIndiaGameUserSettings::SetInvertLookY(bool bValue)
{
	bInvertLookY = bValue;
}

void UGTAIndiaGameUserSettings::SetShowCrosshair(bool bValue)
{
	bShowCrosshair = bValue;
}

void UGTAIndiaGameUserSettings::ApplyNonResolutionSettings()
{
	// Guard against a hand-edited ini before the engine consumes the value.
	MouseSensitivity = ClampSensitivity(MouseSensitivity);
	Super::ApplyNonResolutionSettings();
}

void UGTAIndiaGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	MouseSensitivity = 1.f;
	bInvertLookY = false;
	bShowCrosshair = true;
}
