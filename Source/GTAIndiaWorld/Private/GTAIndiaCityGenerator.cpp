// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaCityGenerator.h"

#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

constexpr float MetresToCentimetres = 100.f;

namespace CityGen
{
	/** Asset paths are content references, not machine paths. Missing ones fall back to grey. */
	const TCHAR* FallbackMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial");

	/** One arterial road: a straight, axis-aligned segment with a width in metres. */
	struct FArterialDef
	{
		FVector2D Start;
		FVector2D End;
		float Width;
	};

	TArray<FArterialDef> MakeArterials(float MainWidth)
	{
		return {
			// Coastal road along the western sea face.
			{FVector2D(-4800.f, -1330.f), FVector2D(1300.f, -1330.f), 26.f},
			// Main east-west spine through the old city and business district.
			{FVector2D(-4600.f, 250.f), FVector2D(1300.f, 250.f), MainWidth},
			// Cross-town links.
			{FVector2D(-2500.f, -1400.f), FVector2D(-2500.f, 1250.f), 22.f},
			{FVector2D(-1100.f, -1400.f), FVector2D(-1100.f, 1250.f), 22.f},
			{FVector2D(600.f, -1400.f), FVector2D(600.f, 1250.f), 22.f},
			// Northern link and east-bank main roads.
			{FVector2D(1450.f, -1200.f), FVector2D(1450.f, 1200.f), MainWidth},
			{FVector2D(1500.f, 1950.f), FVector2D(1500.f, 4050.f), MainWidth},
			{FVector2D(-2300.f, 3000.f), FVector2D(3500.f, 3000.f), 22.f},
		};
	}

	FVector2D ArterialHalfExtent(const FArterialDef& Road, float Margin)
	{
		return FVector2D(
			FMath::Abs(Road.End.X - Road.Start.X) * 0.5f + Road.Width * 0.5f + Margin,
			FMath::Abs(Road.End.Y - Road.Start.Y) * 0.5f + Road.Width * 0.5f + Margin);
	}

	/** True when the rectangle touches the asphalt of any arterial except the ignored one. */
	bool OverlapsArterialAsphalt(const TArray<FArterialDef>& Arterials, int32 IgnoreIndex, const FVector2D& Min, const FVector2D& Max)
	{
		for (int32 Index = 0; Index < Arterials.Num(); ++Index)
		{
			if (Index == IgnoreIndex)
			{
				continue;
			}

			const FArterialDef& Road = Arterials[Index];
			const FVector2D Center = (Road.Start + Road.End) * 0.5f;
			const FVector2D Half = ArterialHalfExtent(Road, 0.f);
			if (Max.X > Center.X - Half.X && Min.X < Center.X + Half.X && Max.Y > Center.Y - Half.Y && Min.Y < Center.Y + Half.Y)
			{
				return true;
			}
		}
		return false;
	}

	/** True when the rectangle touches an arterial corridor, including its footpaths. */
	bool OverlapsArterialCorridor(const TArray<FArterialDef>& Arterials, const FVector2D& Min, const FVector2D& Max)
	{
		for (const FArterialDef& Road : Arterials)
		{
			const FVector2D Center = (Road.Start + Road.End) * 0.5f;
			const FVector2D Half = ArterialHalfExtent(Road, 3.f);
			if (Max.X > Center.X - Half.X && Min.X < Center.X + Half.X && Max.Y > Center.Y - Half.Y && Min.Y < Center.Y + Half.Y)
			{
				return true;
			}
		}
		return false;
	}

	FName PickMaterial(EGTAIndiaDistrictType Type, FRandomStream& Stream)
	{
		switch (Type)
		{
		case EGTAIndiaDistrictType::HighRise:
			return Stream.FRand() < 0.55f ? FName("M_GlassBlue") : (Stream.FRand() < 0.5f ? FName("M_Concrete") : FName("M_ConcreteLight"));

		case EGTAIndiaDistrictType::OldCity:
			return Stream.FRand() < 0.6f ? FName("M_Brick") : (Stream.FRand() < 0.5f ? FName("M_ConcreteDark") : FName("M_ConcreteLight"));

		case EGTAIndiaDistrictType::Market:
			return Stream.FRand() < 0.55f ? FName("M_ConcreteLight") : FName("M_Brick");

		case EGTAIndiaDistrictType::Slum:
			return Stream.FRand() < 0.6f ? FName("M_Tin") : FName("M_Tarpaulin");

		case EGTAIndiaDistrictType::Industrial:
			return Stream.FRand() < 0.5f ? FName("M_ConcreteDark") : FName("M_Tin");

		case EGTAIndiaDistrictType::Park:
			return FName("M_ConcreteLight");

		default:
			return Stream.FRand() < 0.5f ? FName("M_Concrete") : FName("M_ConcreteLight");
		}
	}

	float LotSizeFor(EGTAIndiaDistrictType Type, FRandomStream& Stream)
	{
		switch (Type)
		{
		case EGTAIndiaDistrictType::HighRise:
			return Stream.FRandRange(34.f, 52.f);
		case EGTAIndiaDistrictType::OldCity:
			return Stream.FRandRange(15.f, 24.f);
		case EGTAIndiaDistrictType::Market:
			return Stream.FRandRange(18.f, 30.f);
		case EGTAIndiaDistrictType::Slum:
			return Stream.FRandRange(10.f, 13.f);
		case EGTAIndiaDistrictType::Industrial:
			return Stream.FRandRange(36.f, 62.f);
		case EGTAIndiaDistrictType::Park:
			return Stream.FRandRange(40.f, 70.f);
		default:
			return Stream.FRandRange(22.f, 36.f);
		}
	}

	EGTAIndiaLodGroup LodGroupFor(EGTAIndiaInstanceCategory Category)
	{
		switch (Category)
		{
		case EGTAIndiaInstanceCategory::Land:
		case EGTAIndiaInstanceCategory::Water:
		case EGTAIndiaInstanceCategory::Road:
			return EGTAIndiaLodGroup::Base;

		case EGTAIndiaInstanceCategory::Building:
		case EGTAIndiaInstanceCategory::RoofDetail:
		case EGTAIndiaInstanceCategory::SlumHut:
			return EGTAIndiaLodGroup::Building;

		case EGTAIndiaInstanceCategory::TreeCanopy:
			return EGTAIndiaLodGroup::Canopy;

		case EGTAIndiaInstanceCategory::TreeTrunk:
			return EGTAIndiaLodGroup::Trunk;

		default:
			return EGTAIndiaLodGroup::Detail;
		}
	}

	void Emit(FGTAIndiaPlanJob& Job, const FVector& LocationCm, const FVector& Scale, EGTAIndiaMeshType Mesh, FName Material,
		EGTAIndiaInstanceCategory Category, bool bCollides, bool bCastShadow)
	{
		FGTAIndiaInstancePlan& Plan = Job.Plans.AddDefaulted_GetRef();
		Plan.Transform = FTransform(FRotator::ZeroRotator, LocationCm, Scale);
		Plan.Material = Material;
		Plan.Mesh = Mesh;
		Plan.Category = Category;
		Plan.bCollides = bCollides;
		Plan.bCastShadow = bCastShadow;
	}

	/** Adds a box whose base sits BaseM metres above the street and is HeightM metres tall. */
	void EmitBox(FGTAIndiaPlanJob& Job, const FVector2D& CenterM, const FVector2D& SizeM, float BaseM, float HeightM,
		FName Material, bool bCollides, bool bCastShadow, EGTAIndiaInstanceCategory Category)
	{
		const FVector Scale(FMath::Max(SizeM.X, 0.5f) / 100.f, FMath::Max(SizeM.Y, 0.5f) / 100.f, FMath::Max(HeightM, 0.05f) / 100.f);
		const FVector Location(CenterM.X * MetresToCentimetres, CenterM.Y * MetresToCentimetres, BaseM * MetresToCentimetres + HeightM * 50.f);
		Emit(Job, Location, Scale, EGTAIndiaMeshType::Box, Material, Category, bCollides, bCastShadow);
	}

	/** Adds a cylinder/sphere/cone whose centre is at CenterZCm and whose scale is given directly. */
	void EmitScaled(FGTAIndiaPlanJob& Job, const FVector2D& CenterM, float CenterZCm, const FVector& Scale, EGTAIndiaMeshType Mesh,
		FName Material, EGTAIndiaInstanceCategory Category, bool bCollides = false, bool bCastShadow = false)
	{
		const FVector Location(CenterM.X * MetresToCentimetres, CenterM.Y * MetresToCentimetres, CenterZCm);
		Emit(Job, Location, Scale, Mesh, Material, Category, bCollides, bCastShadow);
	}

	void AddTree(FGTAIndiaPlanJob& Job, const FVector2D& PositionM, FRandomStream& Stream, float Scale)
	{
		if (!Job.bSpawnTrees || Job.Trees >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const float TrunkHeightM = Stream.FRandRange(2.6f, 4.2f) * Scale;
		const float CanopyRadiusM = Stream.FRandRange(2.2f, 3.8f) * Scale;

		// Trunk (engine cylinder is 100 cm across and tall).
		EmitScaled(Job, PositionM, TrunkHeightM * 50.f, FVector(0.35f, 0.35f, TrunkHeightM / 100.f),
			EGTAIndiaMeshType::Cylinder, FName("M_Trunk"), EGTAIndiaInstanceCategory::TreeTrunk);

		// Canopy (engine sphere is 100 cm across): radius in metres means scale = radius * 2.
		EmitScaled(Job, PositionM, TrunkHeightM * 100.f + CanopyRadiusM * 85.f,
			FVector(CanopyRadiusM * 2.f, CanopyRadiusM * 2.f, CanopyRadiusM * 1.5f),
			EGTAIndiaMeshType::Sphere, FName("M_Foliage"), EGTAIndiaInstanceCategory::TreeCanopy);

		++Job.Trees;
	}

	void AddStreetLamp(FGTAIndiaPlanJob& Job, const FVector2D& PositionM, FRandomStream& Stream)
	{
		if (!Job.bSpawnLamps || Job.Lamps >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const float PoleHeightM = Stream.FRandRange(7.f, 9.f);
		EmitScaled(Job, PositionM, PoleHeightM * 50.f, FVector(0.16f, 0.16f, PoleHeightM / 100.f),
			EGTAIndiaMeshType::Cylinder, FName("M_Lamp"), EGTAIndiaInstanceCategory::Lamp);

		EmitScaled(Job, PositionM + FVector2D(0.9f, 0.f), PoleHeightM * 100.f - 20.f, FVector(1.1f, 0.5f, 0.18f),
			EGTAIndiaMeshType::Box, FName("M_Lamp"), EGTAIndiaInstanceCategory::Lamp);

		++Job.Lamps;
	}

	void AddVendorStall(FGTAIndiaPlanJob& Job, const FVector2D& PositionM, FRandomStream& Stream)
	{
		if (!Job.bSpawnVendors || Job.Vendors >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const FName Fabric = Stream.FRand() < 0.5f ? FName("M_FabricRed") : FName("M_FabricYellow");

		EmitBox(Job, PositionM, FVector2D(2.4f, 1.5f), 0.f, 1.1f, FName("M_ConcreteDark"), false, false, EGTAIndiaInstanceCategory::Vendor);
		EmitScaled(Job, PositionM, 165.f, FVector(2.9f, 2.9f, 0.9f), EGTAIndiaMeshType::Cone, Fabric, EGTAIndiaInstanceCategory::Vendor);

		++Job.Vendors;
	}

	void AddRoofTank(FGTAIndiaPlanJob& Job, const FVector2D& CenterM, float RoofM, FRandomStream& Stream)
	{
		if (!Job.bSpawnStreetDetail || Job.RoofTanks >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const float RadiusM = Stream.FRandRange(0.8f, 1.25f);
		const float TankHeightM = Stream.FRandRange(0.9f, 1.3f);

		// Stand: 50 cm tall, base on the roof. Cylinder scale Z is the height in metres.
		EmitScaled(Job, CenterM, RoofM * 100.f + 25.f, FVector(RadiusM * 2.3f, RadiusM * 2.3f, 0.5f),
			EGTAIndiaMeshType::Cylinder, FName("M_ConcreteDark"), EGTAIndiaInstanceCategory::Tank);
		EmitScaled(Job, CenterM, RoofM * 100.f + 50.f + TankHeightM * 50.f,
			FVector(RadiusM * 2.f, RadiusM * 2.f, TankHeightM),
			EGTAIndiaMeshType::Cylinder, FName("M_Tank"), EGTAIndiaInstanceCategory::Tank);
		++Job.RoofTanks;
	}

	void AddWireSpan(FGTAIndiaPlanJob& Job, const FVector2D& StartM, const FVector2D& EndM, float HeightM)
	{
		if (!Job.bSpawnStreetDetail || Job.Wires >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const FVector2D Delta = EndM - StartM;
		const bool bAlongX = FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y);
		const FVector2D Center = (StartM + EndM) * 0.5f;
		const FVector2D Size = bAlongX ? FVector2D(FMath::Abs(Delta.X), 0.04f) : FVector2D(0.04f, FMath::Abs(Delta.Y));

		EmitBox(Job, Center, Size, HeightM, 0.05f, FName("M_Wire"), false, false, EGTAIndiaInstanceCategory::Wire);
		++Job.Wires;
	}

	void AddParkedCar(FGTAIndiaPlanJob& Job, const FVector2D& CenterM, bool bAlongX, FRandomStream& Stream)
	{
		if (!Job.bSpawnStreetDetail || Job.ParkedCars >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const float LengthM = Stream.FRandRange(3.9f, 4.6f);
		constexpr float CarWidthM = 1.8f;
		const FName Paint = Stream.FRand() < 0.5f ? FName("M_CarPaintWhite") : FName("M_CarPaintBlue");

		const FVector2D BodySize = bAlongX ? FVector2D(LengthM, CarWidthM) : FVector2D(CarWidthM, LengthM);
		const FVector2D CabinSize = bAlongX ? FVector2D(LengthM * 0.52f, CarWidthM * 0.9f) : FVector2D(CarWidthM * 0.9f, LengthM * 0.52f);

		EmitBox(Job, CenterM, BodySize, 0.32f, 0.62f, Paint, false, false, EGTAIndiaInstanceCategory::Car);
		EmitBox(Job, CenterM, CabinSize, 0.94f, 0.52f, FName("M_CarGlass"), false, false, EGTAIndiaInstanceCategory::Car);

		const FVector2D Along = bAlongX ? FVector2D(1.f, 0.f) : FVector2D(0.f, 1.f);
		const FVector2D Across = bAlongX ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f);
		const FVector2D WheelSize = bAlongX ? FVector2D(0.62f, 0.22f) : FVector2D(0.22f, 0.62f);
		const float AxleOffset = LengthM * 0.5f - 0.78f;
		const float TrackOffset = CarWidthM * 0.5f - 0.06f;

		for (int32 End = -1; End <= 1; End += 2)
		{
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				EmitBox(Job, CenterM + Along * (End * AxleOffset) + Across * (Side * TrackOffset), WheelSize, 0.05f, 0.55f,
					FName("M_Tank"), false, false, EGTAIndiaInstanceCategory::Car);
			}
		}

		++Job.ParkedCars;
	}

	void AddBusStop(FGTAIndiaPlanJob& Job, const FVector2D& CenterM, bool bAlongX, int32 Side)
	{
		if (!Job.bSpawnStreetDetail || Job.BusStops >= Job.MaxInstancesPerCategory)
		{
			return;
		}

		const FVector2D Along = bAlongX ? FVector2D(1.f, 0.f) : FVector2D(0.f, 1.f);
		const FVector2D Across = bAlongX ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f);
		const FName Metal = FName("M_Lamp");

		const FVector2D RoofSize = bAlongX ? FVector2D(5.f, 1.9f) : FVector2D(1.9f, 5.f);
		EmitBox(Job, CenterM, RoofSize, 2.45f, 0.12f, Metal, false, false, EGTAIndiaInstanceCategory::BusStop);

		const FVector2D PanelSize = bAlongX ? FVector2D(4.6f, 0.1f) : FVector2D(0.1f, 4.6f);
		EmitBox(Job, CenterM + Across * (Side * 0.85f), PanelSize, 0.10f, 2.35f, FName("M_GlassBlue"), false, false, EGTAIndiaInstanceCategory::BusStop);

		const FVector2D PostSize(0.12f, 0.12f);
		for (int32 End = -1; End <= 1; End += 2)
		{
			EmitBox(Job, CenterM + Along * (End * 2.3f) + Across * (Side * 0.85f), PostSize, 0.f, 2.45f, Metal, false, false, EGTAIndiaInstanceCategory::BusStop);
		}

		const FVector2D BenchSize = bAlongX ? FVector2D(3.2f, 0.5f) : FVector2D(0.5f, 3.2f);
		EmitBox(Job, CenterM + Across * (Side * 0.55f), BenchSize, 0.45f, 0.10f, FName("M_ConcreteDark"), false, false, EGTAIndiaInstanceCategory::BusStop);

		const FVector2D PoleCenter = CenterM + Along * 2.6f + Across * (Side * 0.2f);
		EmitBox(Job, PoleCenter, PostSize, 0.f, 3.2f, Metal, false, false, EGTAIndiaInstanceCategory::BusStop);
		const FVector2D FlagSize = bAlongX ? FVector2D(1.1f, 0.08f) : FVector2D(0.08f, 1.1f);
		EmitBox(Job, PoleCenter, FlagSize, 3.0f, 0.55f, FName("M_SignBlue"), false, false, EGTAIndiaInstanceCategory::BusStop);

		++Job.BusStops;
	}

	void AddRoad(FGTAIndiaPlanJob& Job, const FVector2D& StartM, const FVector2D& EndM, float WidthM, float ZCm)
	{
		const FVector2D Delta = EndM - StartM;
		const bool bAlongX = FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y);
		const FVector2D Center = (StartM + EndM) * 0.5f;
		const FVector2D Size = bAlongX
			? FVector2D(FMath::Abs(Delta.X) + WidthM, WidthM)
			: FVector2D(WidthM, FMath::Abs(Delta.Y) + WidthM);

		EmitBox(Job, Center, Size, ZCm / 100.f, 0.15f, FName("M_Asphalt"), false, false, EGTAIndiaInstanceCategory::Road);
		++Job.Roads;
	}

	void AddFootpathRing(FGTAIndiaPlanJob& Job, const TArray<FArterialDef>& Arterials, const FVector2D& InteriorMin, const FVector2D& InteriorMax)
	{
		if (!Job.bSpawnStreetDetail)
		{
			return;
		}

		constexpr float PathWidthM = 3.f;
		constexpr float KerbWidthM = 0.35f;
		constexpr float PathHeightM = 0.30f;
		constexpr float KerbHeightM = 0.32f;

		const FVector2D OuterMin = InteriorMin - FVector2D(PathWidthM, PathWidthM);
		const FVector2D OuterMax = InteriorMax + FVector2D(PathWidthM, PathWidthM);

		auto AddStrip = [&Job, &Arterials](const FVector2D& Min, const FVector2D& Max, FName Material, float Height)
		{
			if (OverlapsArterialAsphalt(Arterials, INDEX_NONE, Min, Max))
			{
				return;
			}

			EmitBox(Job, (Min + Max) * 0.5f, Max - Min, 0.f, Height, Material, false, false, EGTAIndiaInstanceCategory::Footpath);
			++Job.Footpaths;
		};

		// South and north edges span the full width; the sides fill only the interior span so no two
		// footpath tops are coplanar (that would z-fight).
		AddStrip(FVector2D(OuterMin.X, OuterMin.Y), FVector2D(OuterMax.X, OuterMin.Y + KerbWidthM), FName("M_ConcreteDark"), KerbHeightM);
		AddStrip(FVector2D(OuterMin.X, OuterMin.Y + KerbWidthM), FVector2D(OuterMax.X, InteriorMin.Y), FName("M_ConcreteLight"), PathHeightM);
		AddStrip(FVector2D(OuterMin.X, InteriorMax.Y), FVector2D(OuterMax.X, OuterMax.Y - KerbWidthM), FName("M_ConcreteLight"), PathHeightM);
		AddStrip(FVector2D(OuterMin.X, OuterMax.Y - KerbWidthM), FVector2D(OuterMax.X, OuterMax.Y), FName("M_ConcreteDark"), KerbHeightM);

		AddStrip(FVector2D(OuterMin.X, InteriorMin.Y), FVector2D(OuterMin.X + KerbWidthM, InteriorMax.Y), FName("M_ConcreteDark"), KerbHeightM);
		AddStrip(FVector2D(OuterMin.X + KerbWidthM, InteriorMin.Y), FVector2D(InteriorMin.X, InteriorMax.Y), FName("M_ConcreteLight"), PathHeightM);
		AddStrip(FVector2D(InteriorMax.X, InteriorMin.Y), FVector2D(OuterMax.X - KerbWidthM, InteriorMax.Y), FName("M_ConcreteLight"), PathHeightM);
		AddStrip(FVector2D(OuterMax.X - KerbWidthM, InteriorMin.Y), FVector2D(OuterMax.X, InteriorMax.Y), FName("M_ConcreteDark"), KerbHeightM);
	}

	void AddFootpathsAlongRoad(FGTAIndiaPlanJob& Job, const TArray<FArterialDef>& Arterials, const FVector2D& StartM, const FVector2D& EndM, float WidthM, int32 RoadIndex)
	{
		if (!Job.bSpawnStreetDetail)
		{
			return;
		}

		const FVector2D Delta = EndM - StartM;
		const float Length = Delta.Size();
		if (Length < 1.f)
		{
			return;
		}

		const FVector2D Direction = Delta / Length;
		const bool bAlongX = FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y);
		const FVector2D Right = bAlongX ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f);
		const float HalfWidth = WidthM * 0.5f;

		constexpr float FootWidthM = 2.85f;
		constexpr float KerbWidthM = 0.35f;

		auto AddPiece = [&Job, &Arterials, RoadIndex](const FVector2D& Center, const FVector2D& Size, FName Material, float Height)
		{
			const FVector2D Min(Center.X - Size.X * 0.5f, Center.Y - Size.Y * 0.5f);
			const FVector2D Max(Center.X + Size.X * 0.5f, Center.Y + Size.Y * 0.5f);
			if (OverlapsArterialAsphalt(Arterials, RoadIndex, Min, Max))
			{
				return;
			}

			EmitBox(Job, Center, Size, 0.f, Height, Material, false, false, EGTAIndiaInstanceCategory::Footpath);
			++Job.Footpaths;
		};

		constexpr float PieceLengthM = 40.f;
		for (float Distance = 0.f; Distance < Length; Distance += PieceLengthM)
		{
			const float Piece = FMath::Min(PieceLengthM, Length - Distance);
			const FVector2D Base = StartM + Direction * (Distance + Piece * 0.5f);

			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const FVector2D FootCenter = Base + Right * (Side * (HalfWidth + KerbWidthM + FootWidthM * 0.5f));
				const FVector2D KerbCenter = Base + Right * (Side * (HalfWidth + KerbWidthM * 0.5f));
				const FVector2D FootSize = bAlongX ? FVector2D(Piece, FootWidthM) : FVector2D(FootWidthM, Piece);
				const FVector2D KerbSize = bAlongX ? FVector2D(Piece, KerbWidthM) : FVector2D(KerbWidthM, Piece);

				AddPiece(FootCenter, FootSize, FName("M_ConcreteLight"), 0.31f);
				AddPiece(KerbCenter, KerbSize, FName("M_ConcreteDark"), 0.33f);
			}
		}
	}

	void BuildLandAndWater(FGTAIndiaPlanJob& Job)
	{
		// Sea: one big slab six metres below the streets, so the coastline reads as a seawall. It has
		// collision so a player who walks off the sea face lands on water instead of falling out of
		// the world; nothing about its appearance changes.
		const float SeaSize = AGTAIndiaCityGenerator::CitySizeM + 2000.f;
		EmitScaled(Job, FVector2D(0.f, 0.f), -620.f, FVector(SeaSize / 100.f, SeaSize / 100.f, 0.6f),
			EGTAIndiaMeshType::Box, FName("M_Water"), EGTAIndiaInstanceCategory::Water, true, false);

		// Land: one pavement slab per district, top face at z = 0.
		for (const FGTAIndiaDistrictDef& District : Job.Districts)
		{
			const FVector2D Center = (District.MinM + District.MaxM) * 0.5f;
			const FVector2D Size = District.MaxM - District.MinM;
			EmitBox(Job, Center, Size, -1.4f, 1.4f, FName("M_Pavement"), true, false, EGTAIndiaInstanceCategory::Land);
		}
	}

	void BuildBlock(FGTAIndiaPlanJob& Job, const TArray<FArterialDef>& Arterials, const FGTAIndiaDistrictDef& District, FRandomStream& Stream,
		const FVector2D& BlockMin, const FVector2D& BlockMax)
	{
		AddFootpathRing(Job, Arterials, BlockMin, BlockMax);

		const bool bSlum = District.Type == EGTAIndiaDistrictType::Slum;
		const bool bPark = District.Type == EGTAIndiaDistrictType::Park;

		if (bPark && Job.bSpawnTrees)
		{
			for (float X = BlockMin.X; X < BlockMax.X; X += 26.f)
			{
				for (float Y = BlockMin.Y; Y < BlockMax.Y; Y += 26.f)
				{
					if (Stream.FRand() < 0.85f)
					{
						AddTree(Job, FVector2D(X + Stream.FRandRange(-8.f, 8.f), Y + Stream.FRandRange(-8.f, 8.f)), Stream, Stream.FRandRange(0.9f, 1.5f));
					}
				}
			}
		}

		const float Lot = LotSizeFor(District.Type, Stream);
		const int32 LotsX = FMath::Max(1, FMath::FloorToInt((BlockMax.X - BlockMin.X) / Lot));
		const int32 LotsY = FMath::Max(1, FMath::FloorToInt((BlockMax.Y - BlockMin.Y) / Lot));
		const float CellX = (BlockMax.X - BlockMin.X) / LotsX;
		const float CellY = (BlockMax.Y - BlockMin.Y) / LotsY;

		for (int32 IX = 0; IX < LotsX; ++IX)
		{
			for (int32 IY = 0; IY < LotsY; ++IY)
			{
				// Keep a narrow lane between lots so the block does not read as one solid mass.
				const float LaneM = bSlum ? 1.2f : 2.2f;
				const FVector2D LotMin(BlockMin.X + IX * CellX + LaneM, BlockMin.Y + IY * CellY + LaneM);
				const FVector2D LotMax(BlockMin.X + (IX + 1) * CellX - LaneM, BlockMin.Y + (IY + 1) * CellY - LaneM);
				if (LotMax.X - LotMin.X < 3.f || LotMax.Y - LotMin.Y < 3.f)
				{
					continue;
				}

				// Never build on a main road: arterials are cut through the local street grid.
				if (OverlapsArterialCorridor(Arterials, LotMin, LotMax))
				{
					continue;
				}

				if (Stream.FRand() < District.EmptyLotChance)
				{
					if (Job.bSpawnTrees && Stream.FRand() < 0.5f)
					{
						AddTree(Job, (LotMin + LotMax) * 0.5f, Stream, Stream.FRandRange(0.8f, 1.2f));
					}
					continue;
				}

				if (bSlum)
				{
					if (Job.SlumHuts >= Job.MaxInstancesPerCategory)
					{
						continue;
					}

					// A hut is a small tin box with a slightly larger, darker roof.
					const FVector2D Center = (LotMin + LotMax) * 0.5f;
					const FVector2D Size = (LotMax - LotMin) * 0.92f;
					const float Height = Stream.FRandRange(District.MinHeightM, District.MaxHeightM);
					EmitBox(Job, Center, Size, 0.f, Height, PickMaterial(District.Type, Stream), true, true, EGTAIndiaInstanceCategory::SlumHut);
					EmitBox(Job, Center, Size * 1.06f, Height, 0.18f, FName("M_TinDark"), false, false, EGTAIndiaInstanceCategory::RoofDetail);
					++Job.SlumHuts;
					continue;
				}

				if (Job.Buildings >= Job.MaxInstancesPerCategory)
				{
					continue;
				}

				// Ordinary building: a box with a random footprint and a height from the district band.
				const FVector2D Center = (LotMin + LotMax) * 0.5f;
				const float Shrink = Stream.FRandRange(0.55f, 0.92f);
				const FVector2D Size = (LotMax - LotMin) * Shrink;
				const float Height = Stream.FRandRange(District.MinHeightM, District.MaxHeightM);
				const FName Material = PickMaterial(District.Type, Stream);

				EmitBox(Job, Center, Size, 0.f, Height, Material, true, true, EGTAIndiaInstanceCategory::Building);

				// A second, smaller volume on top breaks the skyline of mid-rise blocks.
				if (District.Type == EGTAIndiaDistrictType::MidRise || District.Type == EGTAIndiaDistrictType::OldCity)
				{
					if (Stream.FRand() < 0.3f)
					{
						const FVector2D UpperSize = Size * Stream.FRandRange(0.4f, 0.7f);
						EmitBox(Job, Center + FVector2D(Stream.FRandRange(-2.f, 2.f), Stream.FRandRange(-2.f, 2.f)), UpperSize, Height,
							Stream.FRandRange(2.f, 6.f), Material, false, true, EGTAIndiaInstanceCategory::RoofDetail);
					}
				}

				++Job.Buildings;

				// Ground-floor shops: a signboard and an awning on the two rows that face a street.
				const bool bShopDistrict = District.Type == EGTAIndiaDistrictType::Market
					|| District.Type == EGTAIndiaDistrictType::OldCity
					|| District.Type == EGTAIndiaDistrictType::MidRise;

				if (Job.bSpawnStreetDetail && bShopDistrict && (IY == 0 || IY == LotsY - 1))
				{
					const float ShopChance = District.Type == EGTAIndiaDistrictType::MidRise ? 0.22f : 0.45f;
					if (Stream.FRand() < ShopChance)
					{
						const bool bSouth = (IY == 0);
						const float Outward = bSouth ? -1.f : 1.f;
						const float WallY = bSouth ? Center.Y - Size.Y * 0.5f : Center.Y + Size.Y * 0.5f;
						const float BoardWidth = FMath::Min((LotMax.X - LotMin.X) * 0.75f, 4.5f);
						const FName AwningMat = Stream.FRand() < 0.5f ? FName("M_FabricRed") : FName("M_FabricYellow");
						const FName BoardMat = Stream.FRand() < 0.5f ? FName("M_SignGreen") : FName("M_SignBlue");

						EmitBox(Job, FVector2D(Center.X, WallY + Outward * 0.10f), FVector2D(BoardWidth, 0.18f), 3.3f, 0.85f,
							BoardMat, false, false, EGTAIndiaInstanceCategory::Sign);
						++Job.ShopSigns;

						EmitBox(Job, FVector2D(Center.X, WallY + Outward * 0.85f), FVector2D(BoardWidth, 1.6f), 2.5f, 0.09f,
							AwningMat, false, false, EGTAIndiaInstanceCategory::Awning);
						++Job.Awnings;
					}
				}

				// Rooftop water tank on a concrete stand.
				const bool bTankDistrict = District.Type == EGTAIndiaDistrictType::MidRise || District.Type == EGTAIndiaDistrictType::OldCity;
				if (Job.bSpawnStreetDetail && bTankDistrict && Height < 45.f && Stream.FRand() < 0.24f)
				{
					const float Jitter = FMath::Max(0.5f, Size.X * 0.2f);
					AddRoofTank(Job, Center + FVector2D(Stream.FRandRange(-Jitter, Jitter), Stream.FRandRange(-Jitter, Jitter)), Height, Stream);
				}

				if (Job.bSpawnVendors && (District.Type == EGTAIndiaDistrictType::Market || District.Type == EGTAIndiaDistrictType::OldCity))
				{
					if (Stream.FRand() < 0.12f)
					{
						AddVendorStall(Job, FVector2D(Center.X, LotMin.Y - 1.8f), Stream);
					}
				}
			}
		}

		// Sidewalk trees around the block edge.
		if (Job.bSpawnTrees && !bPark)
		{
			for (float X = BlockMin.X; X < BlockMax.X; X += 22.f)
			{
				if (Stream.FRand() < 0.3f)
				{
					AddTree(Job, FVector2D(X, BlockMin.Y - 2.f), Stream, Stream.FRandRange(0.75f, 1.1f));
				}
			}
		}
	}

	void BuildDistrict(FGTAIndiaPlanJob& Job, const TArray<FArterialDef>& Arterials, const FGTAIndiaDistrictDef& District, FRandomStream& Stream)
	{
		const float Spacing = FMath::Max(District.BlockSpacingM, 40.f);
		const float RoadWidth = FMath::Max(District.RoadWidthM, 6.f);

		// Local street grid.
		for (float X = District.MinM.X; X <= District.MaxM.X + 1.f; X += Spacing)
		{
			AddRoad(Job, FVector2D(X, District.MinM.Y), FVector2D(X, District.MaxM.Y), RoadWidth, 6.f);
		}
		for (float Y = District.MinM.Y; Y <= District.MaxM.Y + 1.f; Y += Spacing)
		{
			AddRoad(Job, FVector2D(District.MinM.X, Y), FVector2D(District.MaxM.X, Y), RoadWidth, 6.f);
		}

		// City blocks between the streets.
		for (float X0 = District.MinM.X; X0 < District.MaxM.X; X0 += Spacing)
		{
			for (float Y0 = District.MinM.Y; Y0 < District.MaxM.Y; Y0 += Spacing)
			{
				const FVector2D BlockMin(X0, Y0);
				const FVector2D BlockMax(FMath::Min(X0 + Spacing, District.MaxM.X), FMath::Min(Y0 + Spacing, District.MaxM.Y));

				// Inset by half a road plus a footpath.
				const float Inset = RoadWidth * 0.5f + 3.f;
				const FVector2D InteriorMin = BlockMin + FVector2D(Inset, Inset);
				const FVector2D InteriorMax = BlockMax - FVector2D(Inset, Inset);
				if (InteriorMax.X - InteriorMin.X < 8.f || InteriorMax.Y - InteriorMin.Y < 8.f)
				{
					continue;
				}

				BuildBlock(Job, Arterials, District, Stream, InteriorMin, InteriorMax);
			}
		}

		// Street trees and lamps along the local grid.
		if (Job.bSpawnTrees)
		{
			for (float X = District.MinM.X; X <= District.MaxM.X; X += Spacing)
			{
				for (float Y = District.MinM.Y; Y <= District.MaxM.Y; Y += 18.f)
				{
					if (Stream.FRand() < 0.22f)
					{
						AddTree(Job, FVector2D(X + RoadWidth * 0.5f + 1.5f, Y), Stream, Stream.FRandRange(0.7f, 1.15f));
					}
				}
			}
		}

		if (Job.bSpawnLamps)
		{
			for (float X = District.MinM.X; X <= District.MaxM.X; X += Spacing)
			{
				for (float Y = District.MinM.Y; Y <= District.MaxM.Y; Y += 80.f)
				{
					if (Stream.FRand() < 0.35f)
					{
						AddStreetLamp(Job, FVector2D(X + RoadWidth * 0.5f - 1.f, Y), Stream);
					}
				}
			}
		}
	}

	void BuildArterials(FGTAIndiaPlanJob& Job)
	{
		const TArray<FArterialDef> Arterials = MakeArterials(Job.ArterialWidthM);

		for (int32 RoadIndex = 0; RoadIndex < Arterials.Num(); ++RoadIndex)
		{
			const FArterialDef& Road = Arterials[RoadIndex];
			AddRoad(Job, Road.Start, Road.End, Road.Width, 9.f);

			const FVector2D Delta = Road.End - Road.Start;
			const float Length = Delta.Size();
			const FVector2D Direction = Delta / FMath::Max(Length, 1.f);
			const bool bAlongX = FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y);
			const FVector2D Right = bAlongX ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f);
			const float HalfWidth = Road.Width * 0.5f;

			AddFootpathsAlongRoad(Job, Arterials, Road.Start, Road.End, Road.Width, RoadIndex);

			auto SpotIsClear = [&Arterials, RoadIndex](const FVector2D& Point, float Radius)
			{
				return !OverlapsArterialAsphalt(Arterials, RoadIndex, Point - FVector2D(Radius, Radius), Point + FVector2D(Radius, Radius));
			};

			// Dashed centre line.
			if (Job.bSpawnStreetDetail)
			{
				for (float Distance = 10.f; Distance + 3.f < Length; Distance += 12.f)
				{
					const FVector2D Center = Road.Start + Direction * (Distance + 1.5f);
					const FVector2D Size = bAlongX ? FVector2D(3.f, 0.3f) : FVector2D(0.3f, 3.f);
					EmitBox(Job, Center, Size, 0.215f, 0.02f, FName("M_RoadPaint"), false, false, EGTAIndiaInstanceCategory::Marking);
					++Job.Markings;
				}
			}

			// Parked cars at the kerb, alternating sides.
			if (Job.bSpawnStreetDetail)
			{
				int32 ParkIndex = 0;
				for (float Distance = 55.f; Distance < Length - 10.f; Distance += 115.f, ++ParkIndex)
				{
					FRandomStream CarStream(RoadIndex * 7919 + ParkIndex * 131);
					if (CarStream.FRand() < 0.45f)
					{
						continue;
					}

					const int32 Side = (ParkIndex % 2 == 0) ? 1 : -1;
					const FVector2D Point = Road.Start + Direction * Distance + Right * (Side * (HalfWidth + 1.7f));
					if (SpotIsClear(Point, 2.6f))
					{
						AddParkedCar(Job, Point, bAlongX, CarStream);
					}
				}
			}

			// A bus stop roughly every 1.5 km.
			if (Job.bSpawnStreetDetail)
			{
				for (float Distance = 180.f; Distance < Length - 20.f; Distance += 1500.f)
				{
					const FVector2D Point = Road.Start + Direction * Distance + Right * (HalfWidth + 1.9f);
					if (SpotIsClear(Point, 3.2f))
					{
						AddBusStop(Job, Point, bAlongX, 1);
					}
				}
			}

			if (!Job.bSpawnLamps)
			{
				continue;
			}

			TArray<FVector2D> SideALamps;
			TArray<FVector2D> SideBLamps;
			const float LampOffset = HalfWidth + 1.2f;

			for (float Distance = 20.f; Distance < Length; Distance += 45.f)
			{
				const FVector2D Point = Road.Start + Direction * Distance;
				FRandomStream DetailStream(static_cast<int32>(Distance) + RoadIndex * 31);
				const FVector2D A = Point + Right * LampOffset;
				const FVector2D B = Point - Right * LampOffset;
				AddStreetLamp(Job, A, DetailStream);
				AddStreetLamp(Job, B, DetailStream);
				SideALamps.Add(A);
				SideBLamps.Add(B);

				if (Job.bSpawnTrees && FMath::Fmod(Distance, 90.f) < 1.f)
				{
					AddTree(Job, Point + Right * (LampOffset + 2.f), DetailStream, 1.05f);
					AddTree(Job, Point - Right * (LampOffset + 2.f), DetailStream, 1.05f);
				}
			}

			// Overhead wires strung between consecutive poles on each side.
			if (Job.bSpawnStreetDetail)
			{
				for (int32 Index = 1; Index < SideALamps.Num(); ++Index)
				{
					AddWireSpan(Job, SideALamps[Index - 1], SideALamps[Index], 6.9f);
					AddWireSpan(Job, SideBLamps[Index - 1], SideBLamps[Index], 7.15f);
				}
			}
		}
	}

	void BuildBridge(FGTAIndiaPlanJob& Job)
	{
		// One road bridge over the creek between the island and the east bank.
		const FVector2D Start(-1200.f, 1180.f);
		const FVector2D End(-1200.f, 2000.f);
		AddRoad(Job, Start, End, Job.BridgeWidthM, 9.f);

		// Piers.
		for (float Y = Start.Y + 40.f; Y < End.Y; Y += 60.f)
		{
			EmitBox(Job, FVector2D(Start.X, Y), FVector2D(3.f, 3.f), -6.f, 9.f, FName("M_ConcreteDark"), false, false, EGTAIndiaInstanceCategory::Road);
		}
	}

	void BuildCityPlan(FGTAIndiaPlanJob& Job)
	{
		const double StartSeconds = FPlatformTime::Seconds();

		BuildLandAndWater(Job);

		const TArray<FArterialDef> Arterials = MakeArterials(Job.ArterialWidthM);
		for (const FGTAIndiaDistrictDef& District : Job.Districts)
		{
			FRandomStream DistrictStream(HashCombine(static_cast<int32>(Job.Seed), GetTypeHash(District.Name)));
			BuildDistrict(Job, Arterials, District, DistrictStream);
		}

		BuildArterials(Job);
		BuildBridge(Job);

		Job.BuildSeconds = FPlatformTime::Seconds() - StartSeconds;
	}
}

AGTAIndiaCityGenerator::AGTAIndiaCityGenerator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	CityRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CityRoot"));
	RootComponent = CityRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));

	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	SphereMesh = SphereFinder.Object;
	ConeMesh = ConeFinder.Object;

	// --- District layout: a Mumbai-inspired peninsula, harbour and creek, all fictional ---

	auto AddDistrict = [this](const TCHAR* Name, EGTAIndiaDistrictType Type, float MinX, float MinY, float MaxX, float MaxY, float MinH, float MaxH, float Spacing, float RoadWidth, float EmptyChance)
	{
		FGTAIndiaDistrictDef Def;
		Def.Name = Name;
		Def.Type = Type;
		Def.MinM = FVector2D(MinX, MinY);
		Def.MaxM = FVector2D(MaxX, MaxY);
		Def.MinHeightM = MinH;
		Def.MaxHeightM = MaxH;
		Def.BlockSpacingM = Spacing;
		Def.RoadWidthM = RoadWidth;
		Def.EmptyLotChance = EmptyChance;
		Districts.Add(Def);
	};

	// West coast: sea-facing towers.
	AddDistrict(TEXT("Marine Face"), EGTAIndiaDistrictType::HighRise, -5000.f, -1500.f, 1400.f, -1150.f, 55.f, 150.f, 190.f, 14.f, 0.25f);
	// The old town, tight low-rise blocks.
	AddDistrict(TEXT("Purani Basti"), EGTAIndiaDistrictType::OldCity, -3800.f, -1150.f, -2200.f, 350.f, 9.f, 24.f, 110.f, 9.f, 0.05f);
	// Bazaar: markets, vendors, awnings.
	AddDistrict(TEXT("Chowk Bazaar"), EGTAIndiaDistrictType::Market, -2200.f, -1150.f, -900.f, 350.f, 8.f, 17.f, 120.f, 10.f, 0.05f);
	// Business district.
	AddDistrict(TEXT("Central Exchange"), EGTAIndiaDistrictType::HighRise, -900.f, -1150.f, 1400.f, 350.f, 60.f, 165.f, 175.f, 12.f, 0.2f);
	// Docks and warehouses along the harbour.
	AddDistrict(TEXT("Kala Pani"), EGTAIndiaDistrictType::Industrial, -3000.f, 350.f, -1000.f, 1300.f, 8.f, 18.f, 150.f, 12.f, 0.15f);
	// Dense low-rise settlement.
	AddDistrict(TEXT("Sewri Flats"), EGTAIndiaDistrictType::Slum, -1000.f, 350.f, 1400.f, 1300.f, 3.f, 5.5f, 95.f, 7.f, 0.02f);
	// Industrial south tip.
	AddDistrict(TEXT("Docklands"), EGTAIndiaDistrictType::Industrial, -5000.f, -1150.f, -3800.f, 350.f, 6.f, 16.f, 140.f, 11.f, 0.15f);
	// Northern residential belt.
	AddDistrict(TEXT("Northgate"), EGTAIndiaDistrictType::MidRise, 1400.f, -1450.f, 2800.f, 1250.f, 12.f, 42.f, 145.f, 11.f, 0.1f);
	// Forested park with scattered buildings.
	AddDistrict(TEXT("Aarey Grove"), EGTAIndiaDistrictType::Park, 2800.f, -1450.f, 4300.f, 1250.f, 6.f, 15.f, 210.f, 9.f, 0.9f);
	// East bank across the creek.
	AddDistrict(TEXT("Creek Colony"), EGTAIndiaDistrictType::Slum, -2400.f, 1900.f, -400.f, 3200.f, 3.f, 5.5f, 95.f, 7.f, 0.02f);
	AddDistrict(TEXT("Eastbank"), EGTAIndiaDistrictType::MidRise, -400.f, 1900.f, 3600.f, 4100.f, 10.f, 38.f, 155.f, 11.f, 0.12f);
	AddDistrict(TEXT("Harbour Yards"), EGTAIndiaDistrictType::Industrial, -5000.f, 1900.f, -2400.f, 3300.f, 8.f, 16.f, 170.f, 12.f, 0.2f);
}

void AGTAIndiaCityGenerator::BeginPlay()
{
	Super::BeginPlay();

	CreateEdgeBlockers();

	if (bBuildOnBeginPlay)
	{
		RebuildCity();
	}
}

void AGTAIndiaCityGenerator::CreateEdgeBlockers()
{
	if (EdgeBlockers.Num() > 0)
	{
		return;
	}

	// The sea slab reaches 1 km past the city on every side; wall it in there so the player can walk
	// onto the water but never off the edge of the geometry. These are collision-only components:
	// no static mesh and no material, so the city looks exactly the same.
	constexpr float WallThicknessM = 50.f;
	constexpr float WallHeightM = 400.f;
	constexpr float WallBaseM = -20.f;
	constexpr float SeaMarginM = 1000.f;

	const float EdgeM = AGTAIndiaCityGenerator::CitySizeM * 0.5f + SeaMarginM;
	const float HalfSpanCm = (EdgeM + WallThicknessM * 0.5f) * MetresToCentimetres;
	const float HalfThicknessCm = WallThicknessM * 0.5f * MetresToCentimetres;
	const float HalfHeightCm = WallHeightM * 0.5f * MetresToCentimetres;
	const float CenterZCm = (WallBaseM + WallHeightM * 0.5f) * MetresToCentimetres;

	auto AddWall = [this](const FVector& LocationCm, const FVector& ExtentCm)
	{
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetupAttachment(CityRoot);
		Wall->SetMobility(EComponentMobility::Movable);
		Wall->SetRelativeLocation(LocationCm);
		Wall->SetBoxExtent(ExtentCm);
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
		Wall->SetGenerateOverlapEvents(false);
		Wall->SetHiddenInGame(true);
		Wall->RegisterComponent();
		AddInstanceComponent(Wall);
		EdgeBlockers.Add(Wall);
	};

	const float EdgeCm = EdgeM * MetresToCentimetres;
	AddWall(FVector(EdgeCm, 0.f, CenterZCm), FVector(HalfThicknessCm, HalfSpanCm, HalfHeightCm));
	AddWall(FVector(-EdgeCm, 0.f, CenterZCm), FVector(HalfThicknessCm, HalfSpanCm, HalfHeightCm));
	AddWall(FVector(0.f, EdgeCm, CenterZCm), FVector(HalfSpanCm, HalfThicknessCm, HalfHeightCm));
	AddWall(FVector(0.f, -EdgeCm, CenterZCm), FVector(HalfSpanCm, HalfThicknessCm, HalfHeightCm));

	UE_LOG(LogTemp, Display,
		TEXT("GTAIndia city bounds: %d invisible edge blockers at +/- %.0f m (%.0f m thick, %.0f m tall), sea surface collidable"),
		EdgeBlockers.Num(), EdgeM, WallThicknessM, WallHeightM);
}

void AGTAIndiaCityGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (PlanJob.IsValid() && !bPlanComplete)
	{
		if (PlanFuture.IsValid() && !PlanFuture.IsReady())
		{
			return;
		}

		CompletePlanJob();
	}

	if (bPlanComplete)
	{
		StreamCells();
	}
}

void AGTAIndiaCityGenerator::RebuildCity()
{
	ClearCity();

	FString ValidationError;
	if (!DistrictsAreValid(Districts, ValidationError))
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia city: invalid district layout: %s"), *ValidationError);
		return;
	}

	StartPlanJob();

	if (!bAsyncGeneration)
	{
		CompletePlanJob();
	}
}

void AGTAIndiaCityGenerator::StartPlanJob()
{
	PlanJob = MakeShared<FGTAIndiaPlanJob, ESPMode::ThreadSafe>();
	PlanJob->Districts = Districts;
	PlanJob->Seed = Seed;
	PlanJob->ArterialWidthM = ArterialWidthM;
	PlanJob->BridgeWidthM = BridgeWidthM;
	PlanJob->bSpawnTrees = bSpawnTrees;
	PlanJob->bSpawnLamps = bSpawnLamps;
	PlanJob->bSpawnVendors = bSpawnVendors;
	PlanJob->bSpawnStreetDetail = bSpawnStreetDetail;
	PlanJob->MaxInstancesPerCategory = MaxInstancesPerCategory;

	if (bAsyncGeneration)
	{
		// The worker only touches plain data in the job; it never sees the actor or a UObject, so a
		// level change or actor destruction mid-plan is harmless.
		TSharedPtr<FGTAIndiaPlanJob, ESPMode::ThreadSafe> Job = PlanJob;
		PlanFuture = Async(EAsyncExecution::ThreadPool, [Job]()
		{
			CityGen::BuildCityPlan(*Job);
		});
	}
	else
	{
		CityGen::BuildCityPlan(*PlanJob);
	}
}

void AGTAIndiaCityGenerator::CompletePlanJob()
{
	if (PlanFuture.IsValid())
	{
		PlanFuture.Get();
		PlanFuture.Reset();
	}

	if (!PlanJob.IsValid())
	{
		return;
	}

	Plans = MoveTemp(PlanJob->Plans);

	BuildingsPlaced = PlanJob->Buildings;
	SlumHutsPlaced = PlanJob->SlumHuts;
	TreesPlaced = PlanJob->Trees;
	LampsPlaced = PlanJob->Lamps;
	VendorsPlaced = PlanJob->Vendors;
	RoadsPlaced = PlanJob->Roads;
	FootpathSegmentsPlaced = PlanJob->Footpaths;
	MarkingsPlaced = PlanJob->Markings;
	WiresPlaced = PlanJob->Wires;
	RoofTanksPlaced = PlanJob->RoofTanks;
	ParkedCarsPlaced = PlanJob->ParkedCars;
	BusStopsPlaced = PlanJob->BusStops;
	ShopSignsPlaced = PlanJob->ShopSigns;
	AwningsPlaced = PlanJob->Awnings;

	const double PlanSeconds = PlanJob->BuildSeconds;

	// Road spans, once: the minimap draws these and traffic drives along them.
	RoadSpans.Reset();
	for (const FGTAIndiaInstancePlan& Plan : Plans)
	{
		if (Plan.Category != EGTAIndiaInstanceCategory::Road)
		{
			continue;
		}

		const FVector Scale = Plan.Transform.GetScale3D();
		if (Scale.X <= KINDA_SMALL_NUMBER && Scale.Y <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		const bool bAlongX = Scale.X >= Scale.Y;
		FGTAIndiaRoadSpan Span;
		Span.CenterM = FVector2D(Plan.Transform.GetLocation().X, Plan.Transform.GetLocation().Y) / MetresToCentimetres;
		Span.DirM = bAlongX ? FVector2D(1.f, 0.f) : FVector2D(0.f, 1.f);
		Span.LengthM = (bAlongX ? Scale.X : Scale.Y) * 100.f;
		Span.HalfWidthM = (bAlongX ? Scale.Y : Scale.X) * 50.f;
		RoadSpans.Add(Span);
	}

	// Group the plan by cell once; streaming then only has to walk indices.
	CellPlans.Reset();
	for (int32 Index = 0; Index < Plans.Num(); ++Index)
	{
		const int64 CellKey = CellKeyForPosition(Plans[Index].Transform.GetLocation());
		CellPlans.FindOrAdd(CellKey).Add(Index);
	}

	bPlanComplete = true;
	PlanJob.Reset();

	UE_LOG(LogTemp, Display,
		TEXT("GTAIndia city plan: %.0f x %.0f m, %d instances in %.0f ms on %s, split into %d cells - %d buildings, %d slum huts, %d trees, %d lamps, %d vendors, %d road segments, %d footpath pieces, %d markings, %d wires, %d roof tanks, %d parked cars, %d bus stops, %d shop signs, %d awnings"),
		CitySizeM, CitySizeM, Plans.Num(), PlanSeconds * 1000.0,
		bAsyncGeneration ? TEXT("a worker thread") : TEXT("the game thread"),
		CellPlans.Num(), BuildingsPlaced, SlumHutsPlaced, TreesPlaced, LampsPlaced, VendorsPlaced, RoadsPlaced,
		FootpathSegmentsPlaced, MarkingsPlaced, WiresPlaced, RoofTanksPlaced, ParkedCarsPlaced, BusStopsPlaced, ShopSignsPlaced, AwningsPlaced);
}

void AGTAIndiaCityGenerator::StreamCells()
{
	const FVector View = ViewLocationCm();
	const double BudgetEnd = FPlatformTime::Seconds() + FMath::Max(ApplyBudgetMs, 0.5f) * 0.001;

	int32 AppliedThisFrame = 0;
	while (AppliedThisFrame < FMath::Max(MaxCellsPerFrame, 1))
	{
		int64 BestKey = 0;
		float BestDistanceSq = TNumericLimits<float>::Max();

		for (const TPair<int64, TArray<int32>>& Pair : CellPlans)
		{
			if (AppliedCells.Contains(Pair.Key))
			{
				continue;
			}

			const float DistanceSq = FVector::DistSquared2D(CellCenterCm(Pair.Key), View);
			if (DistanceSq < BestDistanceSq)
			{
				BestDistanceSq = DistanceSq;
				BestKey = Pair.Key;
			}
		}

		if (BestDistanceSq > FMath::Square(ApplyRadiusM * MetresToCentimetres))
		{
			break;
		}

		ApplyCell(BestKey);
		++AppliedThisFrame;

		if (FPlatformTime::Seconds() >= BudgetEnd)
		{
			break;
		}
	}

	UpdateCellVisibility(View);
	ReportStreamingOnce();
}

void AGTAIndiaCityGenerator::ReportStreamingOnce()
{
	if (bStreamingReported || AppliedCells.Num() == 0)
	{
		return;
	}

	// Wait until every cell inside the apply radius has been uploaded, so the report describes the
	// steady state rather than a half-streamed frame.
	const FVector View = ViewLocationCm();
	const float ApplyRadiusSq = FMath::Square(ApplyRadiusM * MetresToCentimetres);
	for (const TPair<int64, TArray<int32>>& Pair : CellPlans)
	{
		if (!AppliedCells.Contains(Pair.Key) && FVector::DistSquared2D(CellCenterCm(Pair.Key), View) <= ApplyRadiusSq)
		{
			return;
		}
	}

	int32 NearCells = 0;
	int32 MidCells = 0;
	int32 FarCells = 0;
	int32 OffCells = 0;
	for (const TPair<int64, uint8>& Band : CellBands)
	{
		switch (Band.Value)
		{
		case 0: ++NearCells; break;
		case 1: ++MidCells; break;
		case 2: ++FarCells; break;
		default: ++OffCells; break;
		}
	}

	bStreamingReported = true;
	UE_LOG(LogTemp, Display,
		TEXT("GTAIndia city stream: %d of %d cells applied, %d instanced components; LOD bands near %d / mid %d / far %d / off %d (near %.0f m, mid %.0f m, far %.0f m)"),
		AppliedCells.Num(), CellPlans.Num(), Components.Num(), NearCells, MidCells, FarCells, OffCells,
		NearDetailRadiusM, MidDetailRadiusM, FarDetailRadiusM);
}

void AGTAIndiaCityGenerator::ApplyCell(int64 CellKey)
{
	const TArray<int32>* Indices = CellPlans.Find(CellKey);
	if (Indices == nullptr || AppliedCells.Contains(CellKey))
	{
		return;
	}

	for (int32 Index : *Indices)
	{
		const FGTAIndiaInstancePlan& Plan = Plans[Index];
		const FVector Location = Plan.Transform.GetLocation();
		const FVector2D LocationM(Location.X / MetresToCentimetres, Location.Y / MetresToCentimetres);

		UInstancedStaticMeshComponent* Component = GetChunkComponent(
			Plan.Mesh, Plan.Material, CityGen::LodGroupFor(Plan.Category), Plan.bCollides, Plan.bCastShadow, LocationM);
		Component->AddInstance(Plan.Transform, true);
	}

	AppliedCells.Add(CellKey);
}

void AGTAIndiaCityGenerator::UpdateCellVisibility(const FVector& ViewLocationCm3)
{
	const float NearSq = FMath::Square(NearDetailRadiusM * MetresToCentimetres);
	const float MidSq = FMath::Square(MidDetailRadiusM * MetresToCentimetres);
	const float FarSq = FMath::Square(FarDetailRadiusM * MetresToCentimetres);

	for (const TPair<int64, TArray<TPair<UInstancedStaticMeshComponent*, EGTAIndiaLodGroup>>>& Cell : CellComponents)
	{
		const float DistanceSq = FVector::DistSquared2D(CellCenterCm(Cell.Key), ViewLocationCm3);

		// 0 = near (everything), 1 = mid (no props), 2 = far (buildings and roads), 3 = off.
		const uint8 Band = DistanceSq <= NearSq ? 0 : (DistanceSq <= MidSq ? 1 : (DistanceSq <= FarSq ? 2 : 3));

		const uint8* StoredBand = CellBands.Find(Cell.Key);
		if (StoredBand != nullptr && *StoredBand == Band)
		{
			continue;
		}
		CellBands.Add(Cell.Key, Band);

		for (const TPair<UInstancedStaticMeshComponent*, EGTAIndiaLodGroup>& Entry : Cell.Value)
		{
			const EGTAIndiaLodGroup Group = Entry.Value;
			const bool bVisible = Band < 3 && (
				Group == EGTAIndiaLodGroup::Base
				|| Group == EGTAIndiaLodGroup::Building
				|| (Group == EGTAIndiaLodGroup::Canopy && Band <= 1)
				|| (Group == EGTAIndiaLodGroup::Trunk && Band == 0)
				|| (Group == EGTAIndiaLodGroup::Detail && Band == 0));

			Entry.Key->SetVisibility(bVisible, true);

			// Shadows are the expensive part of a distant building; drop them once the cell is far.
			if (Group == EGTAIndiaLodGroup::Building)
			{
				Entry.Key->SetCastShadow(Band <= 1);
			}
		}
	}
}

int64 AGTAIndiaCityGenerator::CellKeyForPosition(const FVector& LocationCm) const
{
	const float SizeCm = FMath::Max(CellSizeM, 100.f) * MetresToCentimetres;
	const int32 CellX = FMath::FloorToInt(LocationCm.X / SizeCm);
	const int32 CellY = FMath::FloorToInt(LocationCm.Y / SizeCm);
	return (static_cast<int64>(static_cast<uint32>(CellX)) << 32) | static_cast<uint32>(CellY);
}

FVector AGTAIndiaCityGenerator::CellCenterCm(int64 CellKey) const
{
	const float SizeCm = FMath::Max(CellSizeM, 100.f) * MetresToCentimetres;
	const int32 CellX = static_cast<int32>(static_cast<uint32>(CellKey >> 32));
	const int32 CellY = static_cast<int32>(static_cast<uint32>(CellKey & 0xffffffffull));
	return FVector((CellX + 0.5f) * SizeCm, (CellY + 0.5f) * SizeCm, 0.f);
}

FVector AGTAIndiaCityGenerator::ViewLocationCm() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const APlayerController* PlayerController = World->GetFirstPlayerController())
		{
			if (PlayerController->PlayerCameraManager != nullptr)
			{
				return PlayerController->PlayerCameraManager->GetCameraLocation();
			}
			if (const APawn* Pawn = PlayerController->GetPawn())
			{
				return Pawn->GetActorLocation();
			}
		}
	}

	return GetActorLocation();
}

void AGTAIndiaCityGenerator::ClearCity()
{
	for (UInstancedStaticMeshComponent* Component : Components)
	{
		if (Component != nullptr)
		{
			Component->DestroyComponent();
		}
	}

	Components.Reset();
	ComponentLookup.Reset();
	CellComponents.Reset();
	CellPlans.Reset();
	CellBands.Reset();
	AppliedCells.Reset();
	Plans.Reset();

	// A plan that is still running keeps its own reference and finishes harmlessly; its result is
	// simply never applied.
	PlanFuture.Reset();
	PlanJob.Reset();
	bPlanComplete = false;
	bStreamingReported = false;

	BuildingsPlaced = 0;
	SlumHutsPlaced = 0;
	TreesPlaced = 0;
	LampsPlaced = 0;
	VendorsPlaced = 0;
	RoadsPlaced = 0;
	FootpathSegmentsPlaced = 0;
	MarkingsPlaced = 0;
	WiresPlaced = 0;
	RoofTanksPlaced = 0;
	ParkedCarsPlaced = 0;
	BusStopsPlaced = 0;
	ShopSignsPlaced = 0;
	AwningsPlaced = 0;
}

UInstancedStaticMeshComponent* AGTAIndiaCityGenerator::GetChunkComponent(EGTAIndiaMeshType Mesh, FName MaterialKey, EGTAIndiaLodGroup LodGroup,
	bool bCollides, bool bCastShadow, const FVector2D& LocationM)
{
	const float CellSize = FMath::Max(CellSizeM, 100.f);
	const int32 CellX = FMath::FloorToInt(LocationM.X / CellSize);
	const int32 CellY = FMath::FloorToInt(LocationM.Y / CellSize);
	const int64 CellKey = (static_cast<int64>(static_cast<uint32>(CellX)) << 32) | static_cast<uint32>(CellY);

	const FString Key = FString::Printf(TEXT("%d_%s_%d_%d_%d_%d_%d"),
		static_cast<int32>(Mesh), *MaterialKey.ToString(), static_cast<int32>(LodGroup), CellX, CellY,
		bCollides ? 1 : 0, bCastShadow ? 1 : 0);

	if (UInstancedStaticMeshComponent** Existing = ComponentLookup.Find(Key))
	{
		return *Existing;
	}

	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetupAttachment(CityRoot);
	Component->SetStaticMesh(MeshFor(Mesh));
	Component->SetMaterial(0, MaterialFor(MaterialKey));
	Component->SetCollisionProfileName(bCollides ? TEXT("BlockAll") : TEXT("NoCollision"));
	Component->SetCastShadow(bCastShadow);
	Component->SetGenerateOverlapEvents(false);
	Component->RegisterComponent();
	AddInstanceComponent(Component);

	Components.Add(Component);
	ComponentLookup.Add(Key, Component);
	CellComponents.FindOrAdd(CellKey).Emplace(Component, LodGroup);

	return Component;
}

UStaticMesh* AGTAIndiaCityGenerator::MeshFor(EGTAIndiaMeshType Mesh) const
{
	switch (Mesh)
	{
	case EGTAIndiaMeshType::Cylinder:
		return CylinderMesh;
	case EGTAIndiaMeshType::Sphere:
		return SphereMesh;
	case EGTAIndiaMeshType::Cone:
		return ConeMesh;
	default:
		return CubeMesh;
	}
}

UMaterialInterface* AGTAIndiaCityGenerator::MaterialFor(FName MaterialKey)
{
	if (UMaterialInterface** Cached = MaterialCache.Find(MaterialKey))
	{
		return *Cached;
	}

	const FString Path = FString::Printf(TEXT("/Game/City/Materials/%s.%s"), *MaterialKey.ToString(), *MaterialKey.ToString());
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path);
	if (!Material)
	{
		Material = LoadObject<UMaterialInterface>(nullptr, CityGen::FallbackMaterialPath);
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia city: material %s missing; using the default grey. Run Content/Python/make_city_materials.py."), *Path);
	}

	LoadedMaterials.Add(Material);
	MaterialCache.Add(MaterialKey, Material);
	return Material;
}

const FGTAIndiaDistrictDef* AGTAIndiaCityGenerator::FindDistrictAt(const TArray<FGTAIndiaDistrictDef>& InDistricts, const FVector2D& PointM)
{
	for (const FGTAIndiaDistrictDef& District : InDistricts)
	{
		if (PointM.X >= District.MinM.X && PointM.X <= District.MaxM.X && PointM.Y >= District.MinM.Y && PointM.Y <= District.MaxM.Y)
		{
			return &District;
		}
	}
	return nullptr;
}

bool AGTAIndiaCityGenerator::BuildPlanForTest(const TArray<FGTAIndiaDistrictDef>& InDistricts, int32 InSeed, int32& OutInstanceCount, int32& OutBuildingCount)
{
	FGTAIndiaPlanJob Job;
	Job.Districts = InDistricts;
	Job.Seed = InSeed;
	Job.ArterialWidthM = 24.f;
	Job.BridgeWidthM = 18.f;

	CityGen::BuildCityPlan(Job);

	OutInstanceCount = Job.Plans.Num();
	OutBuildingCount = Job.Buildings;
	return Job.Plans.Num() > 0;
}

int32 AGTAIndiaCityGenerator::CountCollidableInstancesForTest(const TArray<FGTAIndiaDistrictDef>& InDistricts, int32 InSeed, EGTAIndiaInstanceCategory Category)
{
	FGTAIndiaPlanJob Job;
	Job.Districts = InDistricts;
	Job.Seed = InSeed;
	Job.ArterialWidthM = 24.f;
	Job.BridgeWidthM = 18.f;

	CityGen::BuildCityPlan(Job);

	int32 Count = 0;
	for (const FGTAIndiaInstancePlan& Plan : Job.Plans)
	{
		if (Plan.Category == Category && Plan.bCollides)
		{
			++Count;
		}
	}
	return Count;
}

TArray<FGTAIndiaPedAnchor> AGTAIndiaCityGenerator::BuildPedestrianAnchors(const TArray<FGTAIndiaDistrictDef>& InDistricts, float InArterialWidthM, int32 InSeed, int32 MaxAnchors)
{
	TArray<FGTAIndiaPedAnchor> Anchors;

	const TArray<CityGen::FArterialDef> Arterials = CityGen::MakeArterials(InArterialWidthM);
	FRandomStream Stream(InSeed);

	for (const FGTAIndiaDistrictDef& District : InDistricts)
	{
		const float Spacing = FMath::Max(District.BlockSpacingM, 40.f);
		const float RoadWidth = FMath::Max(District.RoadWidthM, 6.f);
		const float Inset = RoadWidth * 0.5f + 3.f;

		for (float X0 = District.MinM.X; X0 < District.MaxM.X; X0 += Spacing)
		{
			for (float Y0 = District.MinM.Y; Y0 < District.MaxM.Y; Y0 += Spacing)
			{
				const FVector2D InteriorMin(X0 + Inset, Y0 + Inset);
				const FVector2D InteriorMax(FMath::Min(X0 + Spacing, District.MaxM.X) - Inset, FMath::Min(Y0 + Spacing, District.MaxM.Y) - Inset);
				if (InteriorMax.X - InteriorMin.X < 8.f || InteriorMax.Y - InteriorMin.Y < 8.f)
				{
					continue;
				}

				auto AddAnchor = [&Anchors, &Arterials, &District](const FVector2D& Position, const FVector2D& Facing)
				{
					const FVector2D ProbeMin = Position - FVector2D(3.f, 3.f);
					const FVector2D ProbeMax = Position + FVector2D(3.f, 3.f);
					if (CityGen::OverlapsArterialCorridor(Arterials, ProbeMin, ProbeMax))
					{
						return;
					}

					FGTAIndiaPedAnchor& Anchor = Anchors.AddDefaulted_GetRef();
					Anchor.PositionM = Position;
					Anchor.FacingM = Facing;
					Anchor.GroundZM = 0.30f;
					Anchor.DistrictType = District.Type;
				};

				// South and north footpaths face along the street; the east and west ones face across it.
				for (float X = InteriorMin.X; X < InteriorMax.X; X += 26.f)
				{
					const float JitterX = Stream.FRandRange(-5.f, 5.f);
					AddAnchor(FVector2D(X + JitterX, InteriorMin.Y - 1.4f), FVector2D(Stream.FRand() < 0.5f ? 1.f : -1.f, 0.f));
					AddAnchor(FVector2D(X + JitterX, InteriorMax.Y + 1.4f), FVector2D(Stream.FRand() < 0.5f ? 1.f : -1.f, 0.f));
				}

				for (float Y = InteriorMin.Y; Y < InteriorMax.Y; Y += 26.f)
				{
					const float JitterY = Stream.FRandRange(-5.f, 5.f);
					AddAnchor(FVector2D(InteriorMin.X - 1.4f, Y + JitterY), FVector2D(0.f, Stream.FRand() < 0.5f ? 1.f : -1.f));
					AddAnchor(FVector2D(InteriorMax.X + 1.4f, Y + JitterY), FVector2D(0.f, Stream.FRand() < 0.5f ? 1.f : -1.f));
				}
			}
		}
	}

	if (MaxAnchors > 0 && Anchors.Num() > MaxAnchors)
	{
		const int32 Stride = Anchors.Num() / MaxAnchors + 1;
		TArray<FGTAIndiaPedAnchor> Thinned;
		Thinned.Reserve(MaxAnchors);
		for (int32 Index = 0; Index < Anchors.Num() && Thinned.Num() < MaxAnchors; Index += Stride)
		{
			Thinned.Add(Anchors[Index]);
		}
		return Thinned;
	}

	return Anchors;
}

bool AGTAIndiaCityGenerator::DistrictsAreValid(const TArray<FGTAIndiaDistrictDef>& InDistricts, FString& OutError)
{
	if (InDistricts.Num() == 0)
	{
		OutError = TEXT("no districts defined");
		return false;
	}

	const float HalfCity = CitySizeM * 0.5f;

	for (const FGTAIndiaDistrictDef& District : InDistricts)
	{
		if (District.Name.IsEmpty())
		{
			OutError = TEXT("a district has no name");
			return false;
		}
		if (District.MinM.X >= District.MaxM.X || District.MinM.Y >= District.MaxM.Y)
		{
			OutError = FString::Printf(TEXT("%s has an inverted rectangle"), *District.Name);
			return false;
		}
		if (District.MinM.X < -HalfCity || District.MinM.Y < -HalfCity || District.MaxM.X > HalfCity || District.MaxM.Y > HalfCity)
		{
			OutError = FString::Printf(TEXT("%s lies outside the %.0f m city"), *District.Name, CitySizeM);
			return false;
		}
		if (District.MaxHeightM <= District.MinHeightM)
		{
			OutError = FString::Printf(TEXT("%s has an empty height range"), *District.Name);
			return false;
		}
		if (District.BlockSpacingM <= District.RoadWidthM)
		{
			OutError = FString::Printf(TEXT("%s has no room for blocks"), *District.Name);
			return false;
		}
	}

	OutError.Reset();
	return true;
}
