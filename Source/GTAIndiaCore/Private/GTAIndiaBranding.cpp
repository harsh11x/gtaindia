// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaBranding.h"

#define LOCTEXT_NAMESPACE "GTAIndiaBranding"

const FString& UGTAIndiaBrandingSettings::DefaultCodename()
{
	static const FString Codename(TEXT("GTAIndia"));
	return Codename;
}

UGTAIndiaBrandingSettings::UGTAIndiaBrandingSettings()
	: GameTitle(LOCTEXT("GameTitle", "GTAIndia"))
	, Codename(DefaultCodename())
	, StudioName(TEXT("Chowk Interactive"))
{
}

FText UGTAIndiaBrandingLibrary::GetGameTitle()
{
	const UGTAIndiaBrandingSettings* Settings = GetDefault<UGTAIndiaBrandingSettings>();
	return Settings ? Settings->GameTitle : FText::FromString(UGTAIndiaBrandingSettings::DefaultCodename());
}

FString UGTAIndiaBrandingLibrary::GetCodename()
{
	const UGTAIndiaBrandingSettings* Settings = GetDefault<UGTAIndiaBrandingSettings>();
	return Settings ? Settings->Codename : UGTAIndiaBrandingSettings::DefaultCodename();
}

#undef LOCTEXT_NAMESPACE
