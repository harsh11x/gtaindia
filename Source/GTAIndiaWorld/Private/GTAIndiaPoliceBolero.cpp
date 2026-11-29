// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaPoliceBolero.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Body shell: 4.16 m long, 1.72 m wide, roof at 1.96 m. A tall, narrow utility SUV. */
	constexpr float BodyLengthCm = 416.f;
	constexpr float BodyWidthCm = 172.f;
	constexpr float RoofHeightCm = 196.f;

	/** Wheel size and axle positions. */
	constexpr float WheelRadiusCm = 35.f;
	constexpr float WheelWidthCm = 24.f;
	constexpr float AxleFrontCm = 130.f;
	constexpr float AxleRearCm = -126.f;
	constexpr float TrackCm = 78.f;

	/** Door hinge x positions on each side (front door hinge at the B-pillar). */
	constexpr float FrontDoorHingeX = 112.f;
	constexpr float RearDoorHingeX = -12.f;
	constexpr float FrontDoorLength = 110.f;
	constexpr float RearDoorLength = 120.f;
	constexpr float DoorCentreZ = 104.f;

	const TCHAR* PaintPath = TEXT("/Game/City/Characters/M_BoleroBody");
	const TCHAR* StripePath = TEXT("/Game/City/Characters/M_BoleroStripe");
	const TCHAR* DarkPath = TEXT("/Game/City/Characters/M_BoleroDark");
	const TCHAR* ChromePath = TEXT("/Game/City/Characters/M_BoleroChrome");
	const TCHAR* GlassPath = TEXT("/Game/City/Characters/M_BoleroGlass");
	const TCHAR* RedPath = TEXT("/Game/City/Characters/M_BeaconRed");
	const TCHAR* BluePath = TEXT("/Game/City/Characters/M_BeaconBlue");
	const TCHAR* HeadlightPath = TEXT("/Game/City/Characters/M_Headlight");
	const TCHAR* TaillightPath = TEXT("/Game/City/Characters/M_Taillight");
}

AGTAIndiaPoliceBolero::AGTAIndiaPoliceBolero()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	SceneRoot->SetMobility(EComponentMobility::Movable);

	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	BodyPivot->SetupAttachment(SceneRoot);

	// Body panels, wheels, doors and the light bar are created in BeginPlay. Creating components with
	// NewObject in this constructor would run during CDO construction, which the engine rejects.
}

float AGTAIndiaPoliceBolero::GetLengthCm()
{
	return BodyLengthCm;
}

float AGTAIndiaPoliceBolero::GetWidthCm()
{
	return BodyWidthCm;
}

float AGTAIndiaPoliceBolero::GetHeightCm()
{
	return RoofHeightCm;
}

FVector AGTAIndiaPoliceBolero::GetSeatOffsetCm(int32 SeatIndex)
{
	// Right-hand drive: the driver sits on the right, as in India.
	switch (SeatIndex)
	{
	case 0: return FVector(58.f, 46.f, 0.f);   // driver
	case 1: return FVector(58.f, -46.f, 0.f);  // inspector, front left
	case 2: return FVector(-62.f, -46.f, 0.f); // constable A, rear left
	case 3: return FVector(-62.f, 46.f, 0.f);  // constable B, rear right
	default: return FVector::ZeroVector;
	}
}

FName AGTAIndiaPoliceBolero::GetBodyPaintMaterial()
{
	return TEXT("M_BoleroBody");
}

USceneComponent* AGTAIndiaPoliceBolero::AddPivot(const TCHAR* Name)
{
	const FName UniqueName = MakeUniqueObjectName(this, USceneComponent::StaticClass(), FName(Name));
	USceneComponent* Pivot = NewObject<USceneComponent>(this, UniqueName);
	Pivot->SetupAttachment(BodyPivot);
	Pivot->RegisterComponent();
	AddInstanceComponent(Pivot);
	return Pivot;
}

UStaticMeshComponent* AGTAIndiaPoliceBolero::AddPart(const TCHAR* Name, USceneComponent* Parent, const FVector& LocationCm,
	const FVector& Scale, FName MaterialKey, const FRotator& Rotation, bool bShadow)
{
	// Parts are built at runtime, so LoadObject rather than ConstructorHelpers, which may only run in a constructor.
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const bool bWheel = MaterialKey == TEXT("WheelDisc");
	UStaticMesh* Mesh = bWheel ? CylinderMesh : CubeMesh;
	if (!Mesh)
	{
		return nullptr;
	}

	const FName UniqueName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Name));
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, UniqueName);
	Part->SetupAttachment(Parent != nullptr ? Parent : BodyPivot.Get());
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocation(LocationCm);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(bShadow);

	FString Path;
	if (MaterialKey == TEXT("WheelDisc"))
	{
		Path = DarkPath;
	}
	else
	{
		Path = FString::Printf(TEXT("/Game/City/Characters/%s.%s"), *MaterialKey.ToString(), *MaterialKey.ToString());
	}

	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path))
	{
		Part->SetMaterial(0, Material);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia bolero: material %s missing. Run Content/Python/make_story_materials.py."), *Path);
	}

	Part->RegisterComponent();
	AddInstanceComponent(Part);
	Parts.Add(Part);
	return Part;
}

void AGTAIndiaPoliceBolero::BuildShell()
{
	// Engine cube is 100 cm, so a scale is a size in metres.
	AddPart(TEXT("LowerBody"), BodyPivot, FVector(0.f, 0.f, 78.f), FVector(4.16f, 1.72f, 0.92f), TEXT("M_BoleroBody"));
	AddPart(TEXT("Bonnet"), BodyPivot, FVector(148.f, 0.f, 124.f), FVector(1.10f, 1.66f, 0.15f), TEXT("M_BoleroBody"));
	// Greenhouse: a hollow cage, not a box. Beltline band, six pillars and four header rails frame
	// the glass, so the men inside are actually visible through the windows.
	AddPart(TEXT("CabinBase"), BodyPivot, FVector(-30.f, 0.f, 131.f), FVector(2.74f, 1.62f, 0.16f), TEXT("M_BoleroBody"));
	// The pillars sit a few millimetres proud of the glass, never level with it: two faces in the same
	// plane flicker as the camera moves.
	AddPart(TEXT("PillarFL"), BodyPivot, FVector(98.f, -83.5f, 163.f), FVector(0.10f, 0.06f, 0.56f), TEXT("M_BoleroBody"), FRotator(-12.f, 0.f, 0.f), true);
	AddPart(TEXT("PillarFR"), BodyPivot, FVector(98.f, 83.5f, 163.f), FVector(0.10f, 0.06f, 0.56f), TEXT("M_BoleroBody"), FRotator(-12.f, 0.f, 0.f), true);
	AddPart(TEXT("PillarML"), BodyPivot, FVector(-32.f, -83.5f, 163.f), FVector(0.07f, 0.06f, 0.50f), TEXT("M_BoleroBody"));
	AddPart(TEXT("PillarMR"), BodyPivot, FVector(-32.f, 83.5f, 163.f), FVector(0.07f, 0.06f, 0.50f), TEXT("M_BoleroBody"));
	AddPart(TEXT("PillarRL"), BodyPivot, FVector(-161.f, -83.5f, 163.f), FVector(0.12f, 0.06f, 0.52f), TEXT("M_BoleroBody"));
	AddPart(TEXT("PillarRR"), BodyPivot, FVector(-161.f, 83.5f, 163.f), FVector(0.12f, 0.06f, 0.52f), TEXT("M_BoleroBody"));
	AddPart(TEXT("HeaderFront"), BodyPivot, FVector(100.f, 0.f, 185.5f), FVector(0.16f, 1.62f, 0.13f), TEXT("M_BoleroBody"));
	AddPart(TEXT("HeaderRear"), BodyPivot, FVector(-162.f, 0.f, 185.f), FVector(0.14f, 1.62f, 0.12f), TEXT("M_BoleroBody"));
	AddPart(TEXT("HeaderL"), BodyPivot, FVector(-30.f, -83.5f, 184.5f), FVector(2.72f, 0.06f, 0.09f), TEXT("M_BoleroBody"));
	AddPart(TEXT("HeaderR"), BodyPivot, FVector(-30.f, 83.5f, 184.5f), FVector(2.72f, 0.06f, 0.09f), TEXT("M_BoleroBody"));

	// A dark dash under the windscreen, so the cab reads as an interior and not bare paint. It stops
	// short of the front seats and below the window line: the men in them must not clip through it.
	AddPart(TEXT("Dashboard"), BodyPivot, FVector(84.f, 0.f, 132.f), FVector(0.26f, 1.50f, 0.16f), TEXT("M_BoleroDark"));

	AddPart(TEXT("Roof"), BodyPivot, FVector(-30.f, 0.f, 191.f), FVector(2.80f, 1.66f, 0.07f), TEXT("M_BoleroBody"));
	AddPart(TEXT("RoofRailL"), BodyPivot, FVector(-30.f, -78.f, 197.f), FVector(2.40f, 0.06f, 0.05f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);
	AddPart(TEXT("RoofRailR"), BodyPivot, FVector(-30.f, 78.f, 197.f), FVector(2.40f, 0.06f, 0.05f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);

	// Glass: windscreen, rear screen and side windows, inset into the cabin.
	// Widescreen and rear screen run edge to edge so no slit of daylight opens at the corners.
	AddPart(TEXT("Windscreen"), BodyPivot, FVector(96.f, 0.f, 160.f), FVector(0.06f, 1.62f, 0.50f), TEXT("M_BoleroGlass"), FRotator(-12.f, 0.f, 0.f), false);
	AddPart(TEXT("RearScreen"), BodyPivot, FVector(-158.f, 0.f, 160.f), FVector(0.06f, 1.58f, 0.46f), TEXT("M_BoleroGlass"));
	AddPart(TEXT("WindowL"), BodyPivot, FVector(-30.f, -82.f, 160.f), FVector(2.50f, 0.04f, 0.44f), TEXT("M_BoleroGlass"), FRotator::ZeroRotator, false);
	AddPart(TEXT("WindowR"), BodyPivot, FVector(-30.f, 82.f, 160.f), FVector(2.50f, 0.04f, 0.44f), TEXT("M_BoleroGlass"), FRotator::ZeroRotator, false);

	// Blue stripe down both flanks and across the tailgate.
	AddPart(TEXT("StripeL"), BodyPivot, FVector(0.f, -86.6f, 100.f), FVector(4.14f, 0.03f, 0.24f), TEXT("M_BoleroStripe"), FRotator::ZeroRotator, false);
	AddPart(TEXT("StripeR"), BodyPivot, FVector(0.f, 86.6f, 100.f), FVector(4.14f, 0.03f, 0.24f), TEXT("M_BoleroStripe"), FRotator::ZeroRotator, false);
	AddPart(TEXT("StripeRear"), BodyPivot, FVector(-208.5f, 0.f, 100.f), FVector(0.04f, 1.70f, 0.24f), TEXT("M_BoleroStripe"), FRotator::ZeroRotator, false);

	// Front end: grille, lamps, bumper and a bull bar. No badge or lettering anywhere.
	AddPart(TEXT("Grille"), BodyPivot, FVector(209.f, 0.f, 96.f), FVector(0.07f, 1.42f, 0.40f), TEXT("M_BoleroDark"));
	AddPart(TEXT("HeadlampL"), BodyPivot, FVector(209.f, -58.f, 110.f), FVector(0.06f, 0.30f, 0.20f), TEXT("M_Headlight"), FRotator::ZeroRotator, false);
	AddPart(TEXT("HeadlampR"), BodyPivot, FVector(209.f, 58.f, 110.f), FVector(0.06f, 0.30f, 0.20f), TEXT("M_Headlight"), FRotator::ZeroRotator, false);
	AddPart(TEXT("BumperFront"), BodyPivot, FVector(208.f, 0.f, 62.f), FVector(0.22f, 1.72f, 0.30f), TEXT("M_BoleroDark"));
	AddPart(TEXT("BullBarL"), BodyPivot, FVector(220.f, -44.f, 78.f), FVector(0.08f, 0.08f, 0.46f), TEXT("M_BoleroChrome"), FRotator::ZeroRotator, false);
	AddPart(TEXT("BullBarR"), BodyPivot, FVector(220.f, 44.f, 78.f), FVector(0.08f, 0.08f, 0.46f), TEXT("M_BoleroChrome"), FRotator::ZeroRotator, false);
	AddPart(TEXT("BullBarCross"), BodyPivot, FVector(220.f, 0.f, 92.f), FVector(0.08f, 1.00f, 0.07f), TEXT("M_BoleroChrome"), FRotator::ZeroRotator, false);

	// Rear end.
	AddPart(TEXT("BumperRear"), BodyPivot, FVector(-208.f, 0.f, 62.f), FVector(0.22f, 1.72f, 0.30f), TEXT("M_BoleroDark"));
	AddPart(TEXT("TaillampL"), BodyPivot, FVector(-209.f, -62.f, 108.f), FVector(0.05f, 0.20f, 0.28f), TEXT("M_Taillight"), FRotator::ZeroRotator, false);
	AddPart(TEXT("TaillampR"), BodyPivot, FVector(-209.f, 62.f, 108.f), FVector(0.05f, 0.20f, 0.28f), TEXT("M_Taillight"), FRotator::ZeroRotator, false);
	AddPart(TEXT("Plate"), BodyPivot, FVector(-210.f, 0.f, 74.f), FVector(0.03f, 0.42f, 0.14f), TEXT("M_BoleroChrome"), FRotator::ZeroRotator, false);

	// Side steps and mirrors.
	AddPart(TEXT("StepL"), BodyPivot, FVector(-10.f, -88.f, 46.f), FVector(2.10f, 0.12f, 0.06f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);
	AddPart(TEXT("StepR"), BodyPivot, FVector(-10.f, 88.f, 46.f), FVector(2.10f, 0.12f, 0.06f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);
	AddPart(TEXT("MirrorL"), BodyPivot, FVector(100.f, -96.f, 150.f), FVector(0.10f, 0.10f, 0.10f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);
	AddPart(TEXT("MirrorR"), BodyPivot, FVector(100.f, 96.f, 150.f), FVector(0.10f, 0.10f, 0.10f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);
}

void AGTAIndiaPoliceBolero::BuildWheels()
{
	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Tyre = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/Characters/M_Hair"));
	UMaterialInterface* Hub = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/Characters/M_BoleroChrome"));

	const FVector Layout[4] = {
		FVector(AxleFrontCm, -TrackCm, WheelRadiusCm),
		FVector(AxleFrontCm, TrackCm, WheelRadiusCm),
		FVector(AxleRearCm, -TrackCm, WheelRadiusCm),
		FVector(AxleRearCm, TrackCm, WheelRadiusCm),
	};

	for (int32 Index = 0; Index < 4; ++Index)
	{
		// A pivot per wheel: rolled so its local Z is the axle, so spinning the mesh is a yaw.
		const FName PivotName = MakeUniqueObjectName(this, USceneComponent::StaticClass(), FName(*FString::Printf(TEXT("WheelPivot%d"), Index)));
		USceneComponent* Pivot = NewObject<USceneComponent>(this, PivotName);
		Pivot->SetupAttachment(SceneRoot);
		Pivot->SetRelativeLocation(Layout[Index]);
		Pivot->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
		Pivot->RegisterComponent();
		AddInstanceComponent(Pivot);

		const FName TyreName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Tyre%d"), Index)));
		UStaticMeshComponent* TyreMesh = NewObject<UStaticMeshComponent>(this, TyreName);
		TyreMesh->SetupAttachment(Pivot);
		if (CylinderMesh)
		{
			TyreMesh->SetStaticMesh(CylinderMesh);
		}
		TyreMesh->SetMaterial(0, Tyre);
		TyreMesh->SetRelativeScale3D(FVector(WheelRadiusCm * 2.f / 100.f, WheelRadiusCm * 2.f / 100.f, WheelWidthCm / 100.f));
		TyreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TyreMesh->RegisterComponent();
		AddInstanceComponent(TyreMesh);
		WheelMeshes.Add(TyreMesh);

		// A chrome hub so the spin is readable.
		const FName HubName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Hub%d"), Index)));
		UStaticMeshComponent* HubMesh = NewObject<UStaticMeshComponent>(this, HubName);
		HubMesh->SetupAttachment(Pivot);
		if (CylinderMesh)
		{
			HubMesh->SetStaticMesh(CylinderMesh);
		}
		HubMesh->SetMaterial(0, Hub);
		HubMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, (WheelWidthCm + 2.f) / 100.f));
		HubMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HubMesh->RegisterComponent();
		AddInstanceComponent(HubMesh);
	}
}

void AGTAIndiaPoliceBolero::BuildDoors()
{
	const FVector Hinges[4] = {
		FVector(FrontDoorHingeX, -86.f, DoorCentreZ),  // 0 front left
		FVector(RearDoorHingeX, -86.f, DoorCentreZ),   // 1 rear left
		FVector(FrontDoorHingeX, 86.f, DoorCentreZ),   // 2 front right
		FVector(RearDoorHingeX, 86.f, DoorCentreZ),    // 3 rear right
	};
	const float Lengths[4] = { FrontDoorLength, RearDoorLength, FrontDoorLength, RearDoorLength };

	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FName PivotName = MakeUniqueObjectName(this, USceneComponent::StaticClass(), FName(*FString::Printf(TEXT("DoorPivot%d"), Index)));
		USceneComponent* Pivot = NewObject<USceneComponent>(this, PivotName);
		Pivot->SetupAttachment(BodyPivot);
		Pivot->SetRelativeLocation(Hinges[Index]);
		Pivot->RegisterComponent();
		AddInstanceComponent(Pivot);
		DoorPivots.Add(Pivot);

		const FString PartName = FString::Printf(TEXT("Door%d"), Index);
		AddPart(*PartName, Pivot, FVector(-Lengths[Index] * 0.5f, 0.f, 0.f),
			FVector(Lengths[Index] / 100.f, 0.05f, 0.68f), TEXT("M_BoleroBody"), FRotator::ZeroRotator, true);

		// A shallow window frame above the door panel, so an open door still reads as a car door.
		const FString FrameName = FString::Printf(TEXT("DoorGlass%d"), Index);
		AddPart(*FrameName, Pivot, FVector(-Lengths[Index] * 0.5f, 0.f, 42.f),
			FVector(Lengths[Index] * 0.82f / 100.f, 0.04f, 0.30f), TEXT("M_BoleroGlass"), FRotator::ZeroRotator, false);
	}
}

void AGTAIndiaPoliceBolero::BuildLightBar()
{
	AddPart(TEXT("BeaconBase"), BodyPivot, FVector(-20.f, 0.f, 197.f), FVector(0.52f, 1.00f, 0.06f), TEXT("M_BoleroDark"), FRotator::ZeroRotator, false);

	BeaconPivot = AddPivot(TEXT("Beacon"));
	BeaconPivot->SetRelativeLocation(FVector(-20.f, 0.f, 203.f));
	BeaconPivot->SetRelativeRotation(FRotator::ZeroRotator);

	AddPart(TEXT("BeaconRed"), BeaconPivot, FVector(0.f, 24.f, 0.f), FVector(0.20f, 0.46f, 0.13f), TEXT("M_BeaconRed"), FRotator::ZeroRotator, false);
	AddPart(TEXT("BeaconBlue"), BeaconPivot, FVector(0.f, -24.f, 0.f), FVector(0.20f, 0.46f, 0.13f), TEXT("M_BeaconBlue"), FRotator::ZeroRotator, false);

	RedBeaconLight = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("RedBeacon")));
	RedBeaconLight->SetupAttachment(BeaconPivot);
	RedBeaconLight->SetRelativeLocation(FVector(0.f, 26.f, 10.f));
	RedBeaconLight->SetLightColor(FLinearColor(1.f, 0.12f, 0.06f));
	RedBeaconLight->SetAttenuationRadius(1400.f);
	RedBeaconLight->SetCastShadows(false);
	RedBeaconLight->SetIntensity(0.f);
	RedBeaconLight->RegisterComponent();
	AddInstanceComponent(RedBeaconLight);

	BlueBeaconLight = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("BlueBeacon")));
	BlueBeaconLight->SetupAttachment(BeaconPivot);
	BlueBeaconLight->SetRelativeLocation(FVector(0.f, -26.f, 10.f));
	BlueBeaconLight->SetLightColor(FLinearColor(0.10f, 0.20f, 1.f));
	BlueBeaconLight->SetAttenuationRadius(1400.f);
	BlueBeaconLight->SetCastShadows(false);
	BlueBeaconLight->SetIntensity(0.f);
	BlueBeaconLight->RegisterComponent();
	AddInstanceComponent(BlueBeaconLight);
}

void AGTAIndiaPoliceBolero::BeginPlay()
{
	Super::BeginPlay();

	if (!bBuilt)
	{
		BuildShell();
		BuildWheels();
		BuildDoors();
		BuildLightBar();
		bBuilt = true;
	}

	SetBeaconActive(bStartWithBeaconOn);

	UE_LOG(LogTemp, Log, TEXT("GTAIndia bolero: police SUV ready at %s (%.2f x %.2f x %.2f m, 4 seats, %d parts)"),
		*GetActorLocation().ToCompactString(), BodyLengthCm / 100.f, BodyWidthCm / 100.f, RoofHeightCm / 100.f, Parts.Num());
}

void AGTAIndiaPoliceBolero::SetDoorMask(int32 InMask)
{
	DoorMask = InMask & 0x0F;
}

void AGTAIndiaPoliceBolero::SetBeaconActive(bool bInActive)
{
	bBeaconActive = bInActive;
	if (!bBeaconActive)
	{
		if (RedBeaconLight)
		{
			RedBeaconLight->SetIntensity(0.f);
		}
		if (BlueBeaconLight)
		{
			BlueBeaconLight->SetIntensity(0.f);
		}
	}
}

void AGTAIndiaPoliceBolero::SetWheelSpeedCmS(float InSpeedCmS)
{
	WheelSpeedCmS = InSpeedCmS;
}

void AGTAIndiaPoliceBolero::SetBrakePitch(float InPitchDegrees)
{
	TargetBrakePitch = InPitchDegrees;
}

void AGTAIndiaPoliceBolero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Doors: left doors open outward with a positive yaw, right doors with a negative one.
	for (int32 Index = 0; Index < DoorPivots.Num(); ++Index)
	{
		USceneComponent* Pivot = DoorPivots[Index];
		if (!Pivot)
		{
			continue;
		}

		const bool bOpen = (DoorMask & (1 << Index)) != 0;
		const bool bLeft = Index == 0 || Index == 1;
		const float TargetYaw = bOpen ? (bLeft ? 62.f : -62.f) : 0.f;
		const FRotator Current = Pivot->GetRelativeRotation();
		Pivot->SetRelativeRotation(FMath::RInterpTo(Current, FRotator(0.f, TargetYaw, 0.f), DeltaSeconds, 6.5f));
	}

	// Wheels: circumference of a 70 cm tyre is ~220 cm.
	if (WheelSpeedCmS != 0.f)
	{
		WheelSpinDegrees = FMath::Fmod(WheelSpinDegrees + (WheelSpeedCmS * DeltaSeconds / 220.f) * 360.f, 360.f);
	}
	for (UStaticMeshComponent* Wheel : WheelMeshes)
	{
		if (Wheel)
		{
			Wheel->SetRelativeRotation(FRotator(0.f, WheelSpinDegrees, 0.f));
		}
	}

	// Nose dip under braking.
	if (BodyPivot)
	{
		BodyPivot->SetRelativeRotation(FMath::RInterpTo(BodyPivot->GetRelativeRotation(),
			FRotator(TargetBrakePitch, 0.f, 0.f), DeltaSeconds, 5.f));
	}

	// Roof bar: rotate, and alternate the two beacons.
	if (bBeaconActive)
	{
		BeaconPhase += DeltaSeconds;
		if (BeaconPivot)
		{
			BeaconPivot->SetRelativeRotation(FRotator(0.f, FMath::Fmod(BeaconPhase * 320.f, 360.f), 0.f));
		}

		const float Pulse = FMath::Frac(BeaconPhase * 1.6f) < 0.5f ? 1.f : 0.15f;
		if (RedBeaconLight)
		{
			RedBeaconLight->SetIntensity(9000.f * Pulse);
		}
		if (BlueBeaconLight)
		{
			BlueBeaconLight->SetIntensity(9000.f * (1.05f - Pulse));
		}
	}
}
