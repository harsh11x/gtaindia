// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaWheeledVehicle.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GTAIndiaCharacterBase.h"
#include "GTAIndiaVehicleDataAsset.h"
#include "GTAIndiaWheeledMovementComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AGTAIndiaWheeledVehicle::AGTAIndiaWheeledVehicle()
{
	PrimaryActorTick.bCanEverTick = false;

	Chassis = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chassis"));
	RootComponent = Chassis;
	Chassis->SetMobility(EComponentMobility::Movable);
	Chassis->SetCollisionProfileName(TEXT("PhysicsActor"));
	Chassis->SetCanEverAffectNavigation(false);
	Chassis->SetSimulatePhysics(true);
	Chassis->SetGenerateOverlapEvents(true);
	Chassis->BodyInstance.bUseCCD = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Chassis->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Four wheel visuals, ordered front-left, front-right, rear-left, rear-right.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel_%d"), Index));
		Wheel->SetupAttachment(Chassis);
		Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheel->SetGenerateOverlapEvents(false);
		Wheel->SetCanEverAffectNavigation(false);
		if (CylinderMesh.Succeeded())
		{
			Wheel->SetStaticMesh(CylinderMesh.Object);
		}
		WheelVisuals.Add(Wheel);
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(Chassis);
	CameraBoom->TargetArmLength = 650.f;
	CameraBoom->SocketOffset = FVector(0.f, 40.f, 135.f);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->FieldOfView = 85.f;

	Movement = CreateDefaultSubobject<UGTAIndiaWheeledMovementComponent>(TEXT("VehicleMovement"));

	// --- Enhanced Input (same pattern as the on-foot character: C++ subobjects, no assets) ---

	ThrottleAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Throttle"));
	ThrottleAction->ValueType = EInputActionValueType::Axis1D;

	SteeringAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Steering"));
	SteeringAction->ValueType = EInputActionValueType::Axis1D;

	BrakeAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Brake"));
	BrakeAction->ValueType = EInputActionValueType::Boolean;

	HandbrakeAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Handbrake"));
	HandbrakeAction->ValueType = EInputActionValueType::Boolean;

	ExitAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_ExitVehicle"));
	ExitAction->ValueType = EInputActionValueType::Boolean;

	UInputModifierNegate* NegateThrottle = CreateDefaultSubobject<UInputModifierNegate>(TEXT("IMC_Veh_NegateThrottle"));
	UInputModifierNegate* NegateSteering = CreateDefaultSubobject<UInputModifierNegate>(TEXT("IMC_Veh_NegateSteering"));

	VehicleMappingContext = CreateDefaultSubobject<UInputMappingContext>(TEXT("IMC_Vehicle"));

	auto MapKey = [this](const UInputAction* Action, const FKey& Key, std::initializer_list<UInputModifier*> Modifiers)
	{
		FEnhancedActionKeyMapping& Mapping = VehicleMappingContext->MapKey(Action, Key);
		for (UInputModifier* Modifier : Modifiers)
		{
			Mapping.Modifiers.Add(Modifier);
		}
	};

	MapKey(ThrottleAction, EKeys::W, {});
	MapKey(ThrottleAction, EKeys::S, {NegateThrottle});
	MapKey(ThrottleAction, EKeys::Up, {});
	MapKey(ThrottleAction, EKeys::Down, {NegateThrottle});

	MapKey(SteeringAction, EKeys::A, {NegateSteering});
	MapKey(SteeringAction, EKeys::D, {});
	MapKey(SteeringAction, EKeys::Left, {NegateSteering});
	MapKey(SteeringAction, EKeys::Right, {});

	MapKey(BrakeAction, EKeys::SpaceBar, {});
	MapKey(HandbrakeAction, EKeys::LeftShift, {});
	MapKey(ExitAction, EKeys::E, {});
	MapKey(ExitAction, EKeys::Gamepad_FaceButton_Left, {});
}

void AGTAIndiaWheeledVehicle::BeginPlay()
{
	Super::BeginPlay();

	LoadVehicleData();
	ApplyVehicleData();

	if (Movement && VehicleData)
	{
		TArray<UStaticMeshComponent*> Wheels;
		Wheels.Reserve(WheelVisuals.Num());
		for (const TObjectPtr<UStaticMeshComponent>& Wheel : WheelVisuals)
		{
			Wheels.Add(Wheel);
		}
		Movement->Configure(VehicleData, Chassis, Wheels);
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: vehicle '%s' ready at %s (mass %.0f kg, %d wheels)"),
		VehicleData ? *VehicleData->GetName() : TEXT("none"),
		*GetActorLocation().ToCompactString(),
		VehicleData ? VehicleData->MassKg : 0.f,
		WheelVisuals.Num());

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SettleCheckTimer, this, &AGTAIndiaWheeledVehicle::LogSettleState, 4.f, false);
	}
}

void AGTAIndiaWheeledVehicle::LogSettleState()
{
	if (!Movement)
	{
		return;
	}

	const int32 Gear = Movement->GetGear();
	const FString GearText = Gear < 0 ? TEXT("reverse") : FString::Printf(TEXT("gear %d"), Gear + 1);
	UE_LOG(LogTemp, Log, TEXT("GTAIndia: vehicle settling check at %s (%.1f km/h, %d wheels grounded, %s, mass %.0f kg)"),
		*GetActorLocation().ToCompactString(), Movement->GetSpeedKph(), Movement->GetGroundedWheelCount(), *GearText,
		Chassis ? Chassis->GetMass() : 0.f);
}

void AGTAIndiaWheeledVehicle::LoadVehicleData()
{
	if (!VehicleDataAssetPath.IsEmpty())
	{
		VehicleData = LoadObject<UVehicleDataAsset>(nullptr, *VehicleDataAssetPath);
	}

	if (!VehicleData)
	{
		// Keeps the car drivable in a fresh checkout before the data asset generator has run.
		VehicleData = NewObject<UVehicleDataAsset>(this);
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia: vehicle data '%s' not found; using built-in hatchback defaults"),
			*VehicleDataAssetPath);
	}

	FText ValidationError;
	if (!VehicleData->Validate(ValidationError))
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia: vehicle data '%s' is invalid: %s"),
			*VehicleData->GetName(), *ValidationError.ToString());
	}
}

void AGTAIndiaWheeledVehicle::ApplyVehicleData()
{
	if (!VehicleData || !Chassis)
	{
		return;
	}

	// Chassis box: the engine cube is 100 cm, so scale = full size in metres.
	Chassis->SetRelativeScale3D(VehicleData->ChassisExtentCm * 2.f / 100.f);
	Chassis->SetMassOverrideInKg(NAME_None, VehicleData->MassKg, true);

	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = VehicleData->ChaseCameraDistanceCm;
		// Sit the camera above the driver's shoulder: right-hand drive, like Indian cars.
		CameraBoom->SocketOffset = FVector(0.f, VehicleData->DriverSeatOffsetCm.Y * 0.5f, VehicleData->ChaseCameraHeightCm);
	}

	const float DiameterScale = (VehicleData->WheelRadiusCm * 2.f) / 100.f;
	const float WidthScale = VehicleData->WheelWidthCm / 100.f;

	const float HalfBase = VehicleData->WheelBaseCm * 0.5f;
	const float HalfTrack = VehicleData->TrackWidthCm * 0.5f;
	// Same equilibrium used by the movement component, with the wheel hanging at full droop.
	const float GravityCmS2 = FMath::Abs(GetWorld() ? GetWorld()->GetGravityZ() : -980.f);
	const float RestCompression = FMath::Clamp((VehicleData->MassKg * (GravityCmS2 / 100.f) / 4.f) / FMath::Max(VehicleData->SuspensionStiffnessN, 1.f), 0.05f, 0.95f);
	const float MountHeightAboveGround = VehicleData->WheelRadiusCm + VehicleData->SuspensionRestLengthCm * (1.f - RestCompression);
	const float MountZ = MountHeightAboveGround - (VehicleData->GroundClearanceCm + VehicleData->ChassisExtentCm.Z) - VehicleData->SuspensionRestLengthCm;

	// Wheel order matches the movement component: FL, FR, RL, RR.
	const FVector Layout[4] = {
		FVector(HalfBase, -HalfTrack, MountZ),
		FVector(HalfBase, HalfTrack, MountZ),
		FVector(-HalfBase, -HalfTrack, MountZ),
		FVector(-HalfBase, HalfTrack, MountZ),
	};

	for (int32 Index = 0; Index < WheelVisuals.Num(); ++Index)
	{
		UStaticMeshComponent* Wheel = WheelVisuals[Index];
		if (!Wheel)
		{
			continue;
		}
		Wheel->SetRelativeScale3D(FVector(DiameterScale, DiameterScale, WidthScale));
		Wheel->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
		Wheel->SetRelativeLocation(Layout[FMath::Min(Index, 3)]);
	}
}

void AGTAIndiaWheeledVehicle::PawnClientRestart()
{
	Super::PawnClientRestart();

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
	{
		InputSubsystem->ClearAllMappings();
		InputSubsystem->AddMappingContext(VehicleMappingContext, 0);
	}
}

void AGTAIndiaWheeledVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia: vehicle input component is not a UEnhancedInputComponent; check DefaultInput.ini."));
		return;
	}

	EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AGTAIndiaWheeledVehicle::OnThrottle);
	EnhancedInput->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &AGTAIndiaWheeledVehicle::OnSteering);
	EnhancedInput->BindAction(BrakeAction, ETriggerEvent::Started, this, &AGTAIndiaWheeledVehicle::OnBrakeStarted);
	EnhancedInput->BindAction(BrakeAction, ETriggerEvent::Completed, this, &AGTAIndiaWheeledVehicle::OnBrakeCompleted);
	EnhancedInput->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &AGTAIndiaWheeledVehicle::OnHandbrakeStarted);
	EnhancedInput->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &AGTAIndiaWheeledVehicle::OnHandbrakeCompleted);
	EnhancedInput->BindAction(ExitAction, ETriggerEvent::Started, this, &AGTAIndiaWheeledVehicle::OnExitRequested);
}

void AGTAIndiaWheeledVehicle::OnThrottle(const FInputActionValue& Value)
{
	if (Movement)
	{
		Movement->SetThrottleInput(Value.Get<float>());
	}
}

void AGTAIndiaWheeledVehicle::OnSteering(const FInputActionValue& Value)
{
	if (Movement)
	{
		Movement->SetSteeringInput(Value.Get<float>());
	}
}

void AGTAIndiaWheeledVehicle::OnBrakeStarted()
{
	if (Movement)
	{
		Movement->SetBrakeInput(1.f);
	}
}

void AGTAIndiaWheeledVehicle::OnBrakeCompleted()
{
	if (Movement)
	{
		Movement->SetBrakeInput(0.f);
	}
}

void AGTAIndiaWheeledVehicle::OnHandbrakeStarted()
{
	if (Movement)
	{
		Movement->SetHandbrakeInput(true);
	}
}

void AGTAIndiaWheeledVehicle::OnHandbrakeCompleted()
{
	if (Movement)
	{
		Movement->SetHandbrakeInput(false);
	}
}

void AGTAIndiaWheeledVehicle::OnExitRequested()
{
	ExitVehicle();
}

bool AGTAIndiaWheeledVehicle::CanBeEnteredBy(APawn* Driver) const
{
	return Driver != nullptr && DriverCharacter == nullptr;
}

FString AGTAIndiaWheeledVehicle::GetEntryPrompt() const
{
	const FString Name = VehicleData ? VehicleData->DisplayName.ToString() : TEXT("vehicle");
	return FString::Printf(TEXT("Enter %s"), *Name);
}

void AGTAIndiaWheeledVehicle::EnterVehicle(APawn* Driver)
{
	AGTAIndiaCharacterBase* Character = Cast<AGTAIndiaCharacterBase>(Driver);
	if (!Character || !CanBeEnteredBy(Driver))
	{
		return;
	}

	AController* DriverController = Character->GetController();
	if (!DriverController)
	{
		return;
	}

	DriverCharacter = Character;

	// Park the on-foot pawn: hidden, no collision, no movement while its controller is away.
	Character->SetActorHiddenInGame(true);
	Character->SetActorEnableCollision(false);
	if (UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement())
	{
		CharacterMovement->DisableMovement();
	}

	DriverController->Possess(this);

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: entered '%s' (%.0f kg)"),
		VehicleData ? *VehicleData->DisplayName.ToString() : TEXT("vehicle"),
		VehicleData ? VehicleData->MassKg : 0.f);
}

void AGTAIndiaWheeledVehicle::ExitVehicle()
{
	if (!DriverCharacter)
	{
		return;
	}

	AGTAIndiaCharacterBase* Character = DriverCharacter;
	DriverCharacter = nullptr;

	const FVector HalfExtent = VehicleData ? VehicleData->ChassisExtentCm : FVector(205.f, 87.f, 57.f);
	const float CapsuleHalfHeight = Character->GetCapsuleComponent()
		? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 90.f;

	// Step out of the right-hand door, feet on the ground next to the car.
	FVector ExitLocation = GetActorTransform().TransformPosition(FVector(0.f, HalfExtent.Y + 70.f, 0.f));
	ExitLocation.Z = GetActorLocation().Z - HalfExtent.Z + CapsuleHalfHeight + 5.f;

	Character->SetActorHiddenInGame(false);
	Character->SetActorEnableCollision(true);
	Character->SetActorLocation(ExitLocation, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement())
	{
		CharacterMovement->SetMovementMode(MOVE_Walking);
	}

	if (AController* DriverController = GetController())
	{
		DriverController->Possess(Character);
	}

	// Do not coast away on stored input after the driver has left.
	if (Movement)
	{
		Movement->SetThrottleInput(0.f);
		Movement->SetSteeringInput(0.f);
		Movement->SetBrakeInput(0.f);
		Movement->SetHandbrakeInput(false);
	}

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: exited vehicle at %s"), *Character->GetActorLocation().ToCompactString());
}

float AGTAIndiaWheeledVehicle::GetSpeedKph() const
{
	return Movement ? Movement->GetSpeedKph() : 0.f;
}
