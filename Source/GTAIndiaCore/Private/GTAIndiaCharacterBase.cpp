// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaCharacterBase.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GTAIndiaGameUserSettings.h"
#include "GTAIndiaMovementSettings.h"
#include "GTAIndiaVehicleEntryInterface.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"

AGTAIndiaCharacterBase::AGTAIndiaCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// Movement rotates the mesh, not the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(38.f, 90.f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 540.f, 0.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.f;
	// Slightly over the right shoulder so the city is visible past the character.
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 80.f;

	// --- Enhanced Input: actions and the default mapping context as C++ subobjects ---

	MoveAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;

	LookAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	JumpAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Jump"));
	JumpAction->ValueType = EInputActionValueType::Boolean;

	SprintAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Sprint"));
	SprintAction->ValueType = EInputActionValueType::Boolean;

	InteractAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Interact"));
	InteractAction->ValueType = EInputActionValueType::Boolean;

	// One 2D "move" action: W/S swizzle the X axis into Y, A negates X.
	UInputModifierSwizzleAxis* SwizzleYXZ = CreateDefaultSubobject<UInputModifierSwizzleAxis>(TEXT("IMC_Mod_SwizzleYXZ"));
	SwizzleYXZ->Order = EInputAxisSwizzle::YXZ;

	UInputModifierNegate* Negate = CreateDefaultSubobject<UInputModifierNegate>(TEXT("IMC_Mod_Negate"));

	DefaultMappingContext = CreateDefaultSubobject<UInputMappingContext>(TEXT("IMC_Default"));

	auto MapKey = [this](const UInputAction* Action, const FKey& Key, std::initializer_list<UInputModifier*> Modifiers)
	{
		// UInputMappingContext::MapKey is the public 5.7+ API; the raw Mappings array is protected.
		FEnhancedActionKeyMapping& Mapping = DefaultMappingContext->MapKey(Action, Key);
		for (UInputModifier* Modifier : Modifiers)
		{
			Mapping.Modifiers.Add(Modifier);
		}
	};

	MapKey(MoveAction, EKeys::W, {SwizzleYXZ});
	MapKey(MoveAction, EKeys::S, {SwizzleYXZ, Negate});
	MapKey(MoveAction, EKeys::A, {Negate});
	MapKey(MoveAction, EKeys::D, {});
	MapKey(MoveAction, EKeys::Gamepad_Left2D, {});

	MapKey(LookAction, EKeys::Mouse2D, {});
	MapKey(LookAction, EKeys::Gamepad_Right2D, {});

	MapKey(JumpAction, EKeys::SpaceBar, {});
	MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom, {});

	MapKey(SprintAction, EKeys::LeftShift, {});
	MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick, {});

	MapKey(InteractAction, EKeys::E, {});
	MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left, {});
}

void AGTAIndiaCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	const UGTAIndiaMovementSettings* Settings = GetDefault<UGTAIndiaMovementSettings>();
	if (!Settings)
	{
		return;
	}

	WalkSpeed = Settings->WalkSpeed;
	SprintSpeed = Settings->SprintSpeed;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->RotationRate = FRotator(0.f, Settings->RotationRateYaw, 0.f);
	Movement->JumpZVelocity = Settings->JumpZVelocity;
	Movement->AirControl = Settings->AirControl;
	Movement->BrakingDecelerationWalking = Settings->BrakingDecelerationWalking;

	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = Settings->CameraBoomLength;
	}

	VaultMinHeight = Settings->VaultMinHeight;
	VaultMaxHeight = Settings->VaultMaxHeight;
	VaultReach = Settings->VaultReach;
	VaultForwardSpeed = Settings->VaultForwardSpeed;
	VaultUpSpeed = Settings->VaultUpSpeed;

	UE_LOG(LogTemp, Log, TEXT("GTAIndia: character spawned at %s (walk %.0f, sprint %.0f cm/s)"),
		*GetActorLocation().ToCompactString(), WalkSpeed, SprintSpeed);
}

void AGTAIndiaCharacterBase::PawnClientRestart()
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
		InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
		UE_LOG(LogTemp, Log, TEXT("GTAIndia: default input mapping context applied (%d key mappings)"),
			DefaultMappingContext ? DefaultMappingContext->GetMappings().Num() : 0);
	}
}

void AGTAIndiaCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogTemp, Error, TEXT("GTAIndia: player input component is not a UEnhancedInputComponent; check DefaultInput.ini."));
		return;
	}

	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AGTAIndiaCharacterBase::Move);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AGTAIndiaCharacterBase::Look);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AGTAIndiaCharacterBase::OnJumpStarted);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AGTAIndiaCharacterBase::StartSprint);
	EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AGTAIndiaCharacterBase::StopSprint);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AGTAIndiaCharacterBase::OnInteract);
}

void AGTAIndiaCharacterBase::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	// Move relative to where the camera looks, flattened to the ground plane.
	const FRotator YawOnly(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawOnly);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AGTAIndiaCharacterBase::Look(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();

	// Player settings: look speed and vertical inversion come from the Settings page.
	if (const UGTAIndiaGameUserSettings* Settings = UGTAIndiaGameUserSettings::Get())
	{
		Axis *= Settings->MouseSensitivity;
		if (Settings->bInvertLookY)
		{
			Axis.Y = -Axis.Y;
		}
	}

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AGTAIndiaCharacterBase::OnJumpStarted()
{
	if (!TryVault())
	{
		Jump();
	}
}

void AGTAIndiaCharacterBase::OnInteract()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Reach = GetDefault<UGTAIndiaMovementSettings>()->InteractReach;
	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector().GetSafeNormal2D() * Reach;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaInteract), false, this);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return;
	}

	IGTAIndiaVehicleEntryInterface* Vehicle = Cast<IGTAIndiaVehicleEntryInterface>(Hit.GetActor());
	if (Vehicle && Vehicle->CanBeEnteredBy(this))
	{
		Vehicle->EnterVehicle(this);
	}
}

bool AGTAIndiaCharacterBase::IsVaultableHeight(float ObstacleTopZ, float FeetZ, float MinHeight, float MaxHeight)
{
	const float HeightAboveFeet = ObstacleTopZ - FeetZ;
	return HeightAboveFeet >= MinHeight && HeightAboveFeet <= MaxHeight;
}

bool AGTAIndiaCharacterBase::TryVault()
{
	UWorld* World = GetWorld();
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!World || !Capsule || !GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}

	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float FeetZ = GetActorLocation().Z - HalfHeight;
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const FVector ChestStart = GetActorLocation();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaVault), false, this);

	// 1. Something solid straight ahead at chest height?
	FHitResult WallHit;
	if (!World->LineTraceSingleByChannel(WallHit, ChestStart, ChestStart + Forward * VaultReach, ECC_Visibility, Params))
	{
		return false;
	}

	// 2. How tall is it? Probe straight down just past the front face.
	const FVector TopProbeStart = WallHit.ImpactPoint + Forward * 40.f + FVector(0.f, 0.f, VaultMaxHeight + 60.f);
	FHitResult TopHit;
	if (!World->LineTraceSingleByChannel(TopHit, TopProbeStart, TopProbeStart - FVector(0.f, 0.f, VaultMaxHeight + 200.f), ECC_Visibility, Params))
	{
		return false;
	}

	if (!IsVaultableHeight(TopHit.ImpactPoint.Z, FeetZ, VaultMinHeight, VaultMaxHeight))
	{
		return false;
	}

	// 3. Enough headroom on the far side for the capsule?
	const FVector LandingCheck = TopHit.ImpactPoint + Forward * 80.f + FVector(0.f, 0.f, HalfHeight + 10.f);
	FHitResult ClearanceHit;
	if (World->SweepSingleByChannel(ClearanceHit, LandingCheck, LandingCheck, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), HalfHeight), Params))
	{
		return false;
	}

	LaunchCharacter(Forward * VaultForwardSpeed + FVector(0.f, 0.f, VaultUpSpeed), true, true);
	UE_LOG(LogTemp, Log, TEXT("GTAIndia: vault over obstacle top %.1f cm above feet"), TopHit.ImpactPoint.Z - FeetZ);
	return true;
}

void AGTAIndiaCharacterBase::StartSprint()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = SprintSpeed;
	}
}

void AGTAIndiaCharacterBase::StopSprint()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
	}
}
