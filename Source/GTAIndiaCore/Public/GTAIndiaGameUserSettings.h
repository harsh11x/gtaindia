// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "GTAIndiaGameUserSettings.generated.h"

/**
 * Player settings, persisted by the engine in GameUserSettings.ini.
 *
 * Engine settings (window mode, VSync, resolution scale) come from UGameUserSettings; this class
 * adds the gameplay knobs our camera and HUD read. The settings page applies and saves them.
 */
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class GTAINDIACORE_API UGTAIndiaGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UGTAIndiaGameUserSettings();

	/** Returns the active settings object, or null very early in startup. */
	static UGTAIndiaGameUserSettings* Get();

	/** Multiplier on mouse/gamepad look, 0.2 (slow) to 3.0 (fast). */
	UPROPERTY(Config, EditAnywhere, Category = "Controls", meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float MouseSensitivity;

	/** Invert vertical look. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls")
	bool bInvertLookY;

	/** Draw the HUD crosshair. */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	bool bShowCrosshair;

	/** Clamps a sensitivity value into the supported range. */
	static float ClampSensitivity(float Value);

	void SetMouseSensitivity(float Value);
	void SetInvertLookY(bool bValue);
	void SetShowCrosshair(bool bValue);

	virtual void ApplyNonResolutionSettings() override;
	virtual void SetToDefaults() override;
};
