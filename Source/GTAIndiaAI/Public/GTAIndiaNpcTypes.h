// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GTAIndiaNpcTypes.generated.h"

/** Street roles. All fictional everyday people of the city — no real person is depicted. */
UENUM(BlueprintType)
enum class EGTAIndiaNpcRole : uint8
{
	Man,
	Woman,
	Child,
	Elder,
	Shopper,
	Dhobi,
	Milkman,
	NewspaperMan,
	ChaiVendor,
	VegetableVendor
};

/**
 * Everything that makes one NPC look different from the next: skin tone, clothes, hair, headwear and
 * the two prop colours. Sampled deterministically from a seed, so a seed always gives the same person.
 */
USTRUCT(BlueprintType)
struct FGTAIndiaNpcLook
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	EGTAIndiaNpcRole Role = EGTAIndiaNpcRole::Man;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	float HeightScale = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName SkinMaterial = TEXT("M_Skin1");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName HairMaterial = TEXT("M_Hair");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName TorsoMaterial = TEXT("M_KurtaWhite");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName LegsMaterial = TEXT("M_Dhoti");

	/** Saree / dupatta / bag colour. */
	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName AccentMaterial = TEXT("M_SareeRed");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName PropMaterial = TEXT("M_PropMetal");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	FName PropMaterial2 = TEXT("M_PropWood");

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	bool bHeadwear = false;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	bool bLongHair = false;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	bool bMoustache = false;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	bool bSaree = false;

	UPROPERTY(BlueprintReadOnly, Category = "NPC")
	bool bWalking = true;
};

/** Deterministic look for a role: same role + seed, same person. */
FGTAIndiaNpcLook SampleNpcLook(EGTAIndiaNpcRole Role, int32 Seed);

/** Human-readable role name for logs and, later, the HUD. */
FString NpcRoleName(EGTAIndiaNpcRole Role);
