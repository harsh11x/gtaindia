// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaNpcTypes.h"

namespace
{
	const FName SkinMaterials[] = {
		FName("M_Skin1"),
		FName("M_Skin2"),
		FName("M_Skin3"),
		FName("M_Skin4")
	};

	const FName KurtaMaterials[] = {
		FName("M_KurtaWhite"),
		FName("M_KurtaBlue"),
		FName("M_KurtaGreen"),
		FName("M_KurtaSaffron"),
		FName("M_KurtaPink"),
		FName("M_KurtaGrey")
	};

	const FName SareeMaterials[] = {
		FName("M_SareeRed"),
		FName("M_SareeGreen"),
		FName("M_SareeBlue"),
		FName("M_SareeYellow"),
		FName("M_SareePink")
	};

	template <int32 Count>
	FName PickOne(const FName (&Options)[Count], FRandomStream& Stream)
	{
		return Options[Stream.RandRange(0, Count - 1)];
	}
}

FGTAIndiaNpcLook SampleNpcLook(EGTAIndiaNpcRole Role, int32 Seed)
{
	FRandomStream Stream(Seed);

	FGTAIndiaNpcLook Look;
	Look.Role = Role;
	Look.SkinMaterial = PickOne(SkinMaterials, Stream);
	Look.HairMaterial = FName("M_Hair");
	Look.TorsoMaterial = PickOne(KurtaMaterials, Stream);
	Look.LegsMaterial = FName("M_Dhoti");
	Look.AccentMaterial = PickOne(SareeMaterials, Stream);
	Look.PropMaterial = FName("M_PropMetal");
	Look.PropMaterial2 = FName("M_PropWood");
	Look.HeightScale = Stream.FRandRange(0.96f, 1.04f);
	Look.bWalking = true;

	switch (Role)
	{
	case EGTAIndiaNpcRole::Woman:
		Look.HeightScale = Stream.FRandRange(0.88f, 0.98f);
		Look.bSaree = true;
		Look.bLongHair = true;
		Look.LegsMaterial = Look.AccentMaterial;
		break;

	case EGTAIndiaNpcRole::Child:
		Look.HeightScale = Stream.FRandRange(0.55f, 0.68f);
		Look.bSaree = Stream.FRand() < 0.4f;
		Look.bLongHair = Stream.FRand() < 0.5f;
		Look.LegsMaterial = Look.bSaree ? Look.AccentMaterial : FName("M_KurtaBlue");
		break;

	case EGTAIndiaNpcRole::Elder:
		Look.HeightScale = Stream.FRandRange(0.93f, 0.99f);
		Look.TorsoMaterial = FName("M_KurtaWhite");
		Look.bMoustache = Stream.FRand() < 0.6f;
		break;

	case EGTAIndiaNpcRole::Shopper:
		Look.HeightScale = Stream.FRandRange(0.88f, 0.98f);
		Look.bSaree = true;
		Look.bLongHair = true;
		Look.LegsMaterial = Look.AccentMaterial;
		break;

	case EGTAIndiaNpcRole::Dhobi:
		// Washerman: white kurta, Gandhi cap, a bundle of laundry.
		Look.TorsoMaterial = FName("M_KurtaWhite");
		Look.bHeadwear = true;
		Look.PropMaterial = FName("M_PropCloth");
		break;

	case EGTAIndiaNpcRole::Milkman:
		// Doodhwala: white clothes, a yoke with two steel cans.
		Look.TorsoMaterial = FName("M_KurtaWhite");
		Look.bMoustache = true;
		Look.PropMaterial = FName("M_PropMetal");
		break;

	case EGTAIndiaNpcRole::NewspaperMan:
		// Newspaperwala: cap, satchel and a folded paper in hand.
		Look.bHeadwear = true;
		Look.bMoustache = Stream.FRand() < 0.5f;
		Look.PropMaterial = FName("M_PropPaper");
		break;

	case EGTAIndiaNpcRole::ChaiVendor:
		// Chaiwala: stands at his stove, so he does not walk.
		Look.bWalking = false;
		Look.PropMaterial = FName("M_PropMetal");
		Look.PropMaterial2 = FName("M_PropWood");
		break;

	case EGTAIndiaNpcRole::VegetableVendor:
		// Sabziwala: stands behind his cart.
		Look.bWalking = false;
		Look.PropMaterial = FName("M_PropProduce");
		Look.PropMaterial2 = FName("M_PropWood");
		break;

	default:
		Look.bMoustache = Stream.FRand() < 0.45f;
		break;
	}

	return Look;
}

FString NpcRoleName(EGTAIndiaNpcRole Role)
{
	switch (Role)
	{
	case EGTAIndiaNpcRole::Woman:
		return TEXT("Woman");
	case EGTAIndiaNpcRole::Child:
		return TEXT("Child");
	case EGTAIndiaNpcRole::Elder:
		return TEXT("Elder");
	case EGTAIndiaNpcRole::Shopper:
		return TEXT("Shopper");
	case EGTAIndiaNpcRole::Dhobi:
		return TEXT("Dhobi");
	case EGTAIndiaNpcRole::Milkman:
		return TEXT("Milkman");
	case EGTAIndiaNpcRole::NewspaperMan:
		return TEXT("Newspaper man");
	case EGTAIndiaNpcRole::ChaiVendor:
		return TEXT("Chai vendor");
	case EGTAIndiaNpcRole::VegetableVendor:
		return TEXT("Vegetable vendor");
	default:
		return TEXT("Man");
	}
}
