// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "GameFramework/Actor.h"
#include "GTAIndiaCityGenerator.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;

/** How a district looks and what gets built in it. */
UENUM()
enum class EGTAIndiaDistrictType : uint8
{
	HighRise,
	MidRise,
	OldCity,
	Market,
	Slum,
	Industrial,
	Park
};

/**
 * One rectangular district. This is the only place the city's layout lives, so a designer can
 * reshape the city in the editor without touching code.
 *
 * Coordinates are metres: X is north-south (positive = north), Y is east-west (positive = east).
 * The map spans -5000..5000 on both axes (10 km square).
 */
USTRUCT()
struct FGTAIndiaDistrictDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "District")
	FString Name;

	UPROPERTY(EditAnywhere, Category = "District")
	EGTAIndiaDistrictType Type = EGTAIndiaDistrictType::MidRise;

	UPROPERTY(EditAnywhere, Category = "District")
	FVector2D MinM = FVector2D(-500.f, -500.f);

	UPROPERTY(EditAnywhere, Category = "District")
	FVector2D MaxM = FVector2D(500.f, 500.f);

	UPROPERTY(EditAnywhere, Category = "District")
	float MinHeightM = 10.f;

	UPROPERTY(EditAnywhere, Category = "District")
	float MaxHeightM = 30.f;

	/** Distance between local streets, metres. */
	UPROPERTY(EditAnywhere, Category = "District")
	float BlockSpacingM = 140.f;

	/** Local street width, metres. */
	UPROPERTY(EditAnywhere, Category = "District")
	float RoadWidthM = 10.f;

	/** Chance a lot is left empty for a courtyard or plaza, 0..1. */
	UPROPERTY(EditAnywhere, Category = "District")
	float EmptyLotChance = 0.1f;
};

/**
 * One place a pedestrian can stand: on a footpath, at street level, facing along the street.
 * Pure data, so populations can be placed without a navmesh or a line trace.
 */
struct FGTAIndiaPedAnchor
{
	FVector2D PositionM = FVector2D::ZeroVector;
	FVector2D FacingM = FVector2D(1.f, 0.f);
	float GroundZM = 0.30f;
	EGTAIndiaDistrictType DistrictType = EGTAIndiaDistrictType::MidRise;
};

/**
 * One straight stretch of road, derived from the plan. The minimap and the traffic system both
 * need to know where the roads are without walking 135k instance plans themselves.
 *
 * Roads are axis-aligned boxes: the long side is the driving direction, the short side the width.
 */
struct GTAINDIAWORLD_API FGTAIndiaRoadSpan
{
	FVector2D CenterM = FVector2D::ZeroVector;
	FVector2D DirM = FVector2D(1.f, 0.f);
	float LengthM = 0.f;
	float HalfWidthM = 0.f;

	/** World-space ends of the centre line, metres. */
	FVector2D StartM() const { return CenterM - DirM * (LengthM * 0.5f); }
	FVector2D EndM() const { return CenterM + DirM * (LengthM * 0.5f); }
};

/** Which engine primitive an instance draws with. */
enum class EGTAIndiaMeshType : uint8
{
	Box,
	Cylinder,
	Sphere,
	Cone
};

/**
 * What an instance is. The category decides two things: which LOD group it belongs to (so detail
 * can drop out with distance) and whether it collides.
 */
enum class EGTAIndiaInstanceCategory : uint8
{
	Land,
	Water,
	Road,
	Footpath,
	Building,
	RoofDetail,
	SlumHut,
	TreeTrunk,
	TreeCanopy,
	Lamp,
	Vendor,
	Marking,
	Sign,
	Awning,
	Wire,
	Tank,
	Car,
	BusStop
};

/** LOD groups, coarser than categories so a cell needs few components. */
enum class EGTAIndiaLodGroup : uint8
{
	Base = 0,      // land, water, roads: always drawn
	Building = 1,  // buildings, roofs, huts: drawn out to the far radius
	Canopy = 2,    // tree canopy: near and mid only
	Trunk = 3,     // tree trunk: near only
	Detail = 4     // props, markings, footpaths: near only
};

/**
 * One instance, ready to upload. A plan holds no UObjects, so the whole city can be planned on a
 * worker thread; the game thread only turns plans into instanced mesh components in small batches.
 */
struct FGTAIndiaInstancePlan
{
	FTransform Transform = FTransform::Identity;
	FName Material;
	EGTAIndiaMeshType Mesh = EGTAIndiaMeshType::Box;
	EGTAIndiaInstanceCategory Category = EGTAIndiaInstanceCategory::Building;
	bool bCollides = false;
	bool bCastShadow = false;
};

/**
 * Input and output of one city plan build. Everything here is plain data (no UObjects), so it can
 * be filled on a worker thread without touching the game thread or the actor's lifetime.
 */
struct FGTAIndiaPlanJob
{
	TArray<FGTAIndiaDistrictDef> Districts;
	int32 Seed = 0;
	float ArterialWidthM = 24.f;
	float BridgeWidthM = 18.f;
	bool bSpawnTrees = true;
	bool bSpawnLamps = true;
	bool bSpawnVendors = true;
	bool bSpawnStreetDetail = true;
	int32 MaxInstancesPerCategory = 60000;

	TArray<FGTAIndiaInstancePlan> Plans;
	double BuildSeconds = 0.0;

	int32 Buildings = 0;
	int32 SlumHuts = 0;
	int32 Trees = 0;
	int32 Lamps = 0;
	int32 Vendors = 0;
	int32 Roads = 0;
	int32 Footpaths = 0;
	int32 Markings = 0;
	int32 Wires = 0;
	int32 RoofTanks = 0;
	int32 ParkedCars = 0;
	int32 BusStops = 0;
	int32 ShopSigns = 0;
	int32 Awnings = 0;
};

/**
 * Builds the whole city as instanced meshes when the level starts.
 *
 * Three stages, so a 10 km city never stalls a frame:
 *  1. PLAN (worker thread): deterministic, UObject-free list of every instance, from the same
 *     district table the phase-1 generator used. Same seed, same city.
 *  2. APPLY (game thread, time-budgeted): plans are grouped into square cells and uploaded into
 *     instanced mesh components only when a cell comes within ApplyRadiusM of the camera.
 *  3. STREAM (every tick): each applied cell is assigned a distance band and only the LOD groups
 *     that band needs stay visible; far cells drop detail, then trees, then everything.
 *
 * Why not World Partition: WP streams *saved* actors in baked cells and needs an editor-side
 * partition/bake step. This city is generated from one actor's data at runtime and changes with a
 * seed, so WP cells would contain nothing to stream. The cell scheme here gives the same runtime
 * behaviour (cells applied and culled by distance) without a bake. See docs/DECISIONS.md D16.
 */
UCLASS()
class GTAINDIAWORLD_API AGTAIndiaCityGenerator : public AActor
{
	GENERATED_BODY()

public:
	AGTAIndiaCityGenerator();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Clears and restarts the whole city (plan on a worker, then streamed in). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "City")
	void RebuildCity();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "City")
	void ClearCity();

	/** Edge length of the square city, metres. */
	static constexpr float CitySizeM = 10000.f;

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetBuildingCount() const { return BuildingsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetSlumHutCount() const { return SlumHutsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetTreeCount() const { return TreesPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetLampCount() const { return LampsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetVendorCount() const { return VendorsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetRoadSegmentCount() const { return RoadsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetFootpathSegmentCount() const { return FootpathSegmentsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetMarkingCount() const { return MarkingsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetParkedCarCount() const { return ParkedCarsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetBusStopCount() const { return BusStopsPlaced; }

	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetChunkComponentCount() const { return Components.Num(); }

	/** Number of cells the plan was split into. */
	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetCellCount() const { return CellPlans.Num(); }

	/** Number of cells uploaded to instanced meshes so far. */
	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetAppliedCellCount() const { return AppliedCells.Num(); }

	UFUNCTION(BlueprintPure, Category = "City")
	bool IsGenerationPending() const { return PlanJob.IsValid() && !bPlanComplete; }

	/** Invisible walls around the playable square, created once at BeginPlay. */
	UFUNCTION(BlueprintPure, Category = "City")
	int32 GetEdgeBlockerCount() const { return EdgeBlockers.Num(); }

	/** Straight road stretches from the finished plan (empty until the plan is built). */
	const TArray<FGTAIndiaRoadSpan>& GetRoadSpans() const { return RoadSpans; }

	/** First district containing the point (metres), or null when the point is water/outside. */
	static const FGTAIndiaDistrictDef* FindDistrictAt(const TArray<FGTAIndiaDistrictDef>& InDistricts, const FVector2D& PointM);

	/** Structural check used by automation tests and by RebuildCity before it starts. */
	static bool DistrictsAreValid(const TArray<FGTAIndiaDistrictDef>& InDistricts, FString& OutError);

	/**
	 * Builds a full plan synchronously with default settings. Used by automation tests to prove the
	 * planner works and is deterministic without a world, a camera or a worker thread.
	 */
	static bool BuildPlanForTest(const TArray<FGTAIndiaDistrictDef>& InDistricts, int32 InSeed, int32& OutInstanceCount, int32& OutBuildingCount);

	/** Counts planned instances of one category that have collision. Used to prove the sea blocks. */
	static int32 CountCollidableInstancesForTest(const TArray<FGTAIndiaDistrictDef>& InDistricts, int32 InSeed, EGTAIndiaInstanceCategory Category);

	/**
	 * Deterministic footpath points for pedestrians: both sides of every block, at street level,
	 * skipping arterial corridors. Needs no world, so it is unit tested and used by the NPC spawner.
	 */
	static TArray<FGTAIndiaPedAnchor> BuildPedestrianAnchors(const TArray<FGTAIndiaDistrictDef>& InDistricts, float InArterialWidthM, int32 InSeed, int32 MaxAnchors = 6000);

	/** Deterministic seed: same seed, same city. */
	UPROPERTY(EditAnywhere, Category = "City")
	int32 Seed = 20261129;

	UPROPERTY(EditAnywhere, Category = "City")
	bool bBuildOnBeginPlay = true;

	/** Build the plan on a worker thread instead of blocking the frame. */
	UPROPERTY(EditAnywhere, Category = "City")
	bool bAsyncGeneration = true;

	UPROPERTY(EditAnywhere, Category = "City")
	TArray<FGTAIndiaDistrictDef> Districts;

	UPROPERTY(EditAnywhere, Category = "City|Roads")
	float ArterialWidthM = 24.f;

	UPROPERTY(EditAnywhere, Category = "City|Roads")
	float BridgeWidthM = 18.f;

	UPROPERTY(EditAnywhere, Category = "City|Detail")
	bool bSpawnTrees = true;

	UPROPERTY(EditAnywhere, Category = "City|Detail")
	bool bSpawnLamps = true;

	UPROPERTY(EditAnywhere, Category = "City|Detail")
	bool bSpawnVendors = true;

	/** Footpaths, kerbs, markings, shop signs, awnings, wires, roof tanks, parked cars, bus stops. */
	UPROPERTY(EditAnywhere, Category = "City|Detail")
	bool bSpawnStreetDetail = true;

	/** Square cell edge, metres. Cells are the unit of streaming, application and culling. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming", meta = (ClampMin = "250.0"))
	float CellSizeM = 1000.f;

	/** Inside this radius every instance is drawn. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming")
	float NearDetailRadiusM = 1500.f;

	/** Inside this radius buildings and trees keep detail; street props are dropped. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming")
	float MidDetailRadiusM = 3500.f;

	/** Inside this radius only buildings and roads are drawn (no trunks, canopies or props). */
	UPROPERTY(EditAnywhere, Category = "City|Streaming")
	float FarDetailRadiusM = 7000.f;

	/** Cells are only uploaded to the GPU once they come within this radius of the camera. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming")
	float ApplyRadiusM = 7000.f;

	/** Upload budget: cells applied per frame, and the milliseconds that is allowed to take. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming", meta = (ClampMin = "1"))
	int32 MaxCellsPerFrame = 2;

	UPROPERTY(EditAnywhere, Category = "City|Streaming", meta = (ClampMin = "0.5"))
	float ApplyBudgetMs = 4.f;

	/** Safety valve so a bad district value cannot generate millions of instances. */
	UPROPERTY(EditAnywhere, Category = "City|Streaming", meta = (ClampMin = "1000"))
	int32 MaxInstancesPerCategory = 60000;

private:
	/** Four invisible walls at the outer edge of the sea slab so nothing can leave the map. */
	void CreateEdgeBlockers();

	void StartPlanJob();
	void CompletePlanJob();
	void StreamCells();
	void ReportStreamingOnce();
	void UpdateCellVisibility(const FVector& ViewLocationCm);
	void ApplyCell(int64 CellKey);
	int64 CellKeyForPosition(const FVector& LocationCm) const;
	FVector CellCenterCm(int64 CellKey) const;
	FVector ViewLocationCm() const;

	UInstancedStaticMeshComponent* GetChunkComponent(EGTAIndiaMeshType Mesh, FName MaterialKey, EGTAIndiaLodGroup LodGroup, bool bCollides, bool bCastShadow, const FVector2D& LocationM);
	UStaticMesh* MeshFor(EGTAIndiaMeshType Mesh) const;
	UMaterialInterface* MaterialFor(FName MaterialKey);

	UPROPERTY()
	TObjectPtr<USceneComponent> CityRoot;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Components;

	/** Collision-only boxes: no mesh, no material, nothing to see. */
	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> EdgeBlockers;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;

	/** Keeps loaded materials alive; keyed by MaterialKey. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> LoadedMaterials;

	TMap<FString, UInstancedStaticMeshComponent*> ComponentLookup;
	TMap<FName, UMaterialInterface*> MaterialCache;
	TMap<int64, TArray<TPair<UInstancedStaticMeshComponent*, EGTAIndiaLodGroup>>> CellComponents;
	TMap<int64, TArray<int32>> CellPlans;
	TMap<int64, uint8> CellBands;
	TSet<int64> AppliedCells;
	TArray<FGTAIndiaInstancePlan> Plans;

	/** Derived once from Plans so the minimap and traffic do not rescan the plan every frame. */
	TArray<FGTAIndiaRoadSpan> RoadSpans;

	TSharedPtr<FGTAIndiaPlanJob, ESPMode::ThreadSafe> PlanJob;
	TFuture<void> PlanFuture;
	bool bPlanComplete = false;
	bool bStreamingReported = false;

	int32 BuildingsPlaced = 0;
	int32 SlumHutsPlaced = 0;
	int32 TreesPlaced = 0;
	int32 LampsPlaced = 0;
	int32 VendorsPlaced = 0;
	int32 RoadsPlaced = 0;
	int32 FootpathSegmentsPlaced = 0;
	int32 MarkingsPlaced = 0;
	int32 WiresPlaced = 0;
	int32 RoofTanksPlaced = 0;
	int32 ParkedCarsPlaced = 0;
	int32 BusStopsPlaced = 0;
	int32 ShopSignsPlaced = 0;
	int32 AwningsPlaced = 0;
};
