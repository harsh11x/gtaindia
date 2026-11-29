// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaPlayerCharacter.h"

#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "GTAIndiaPlayerStatusComponent.h"
#include "GTAIndiaPrimitiveBodyComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

AGTAIndiaPlayerCharacter::AGTAIndiaPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Status = CreateDefaultSubobject<UGTAIndiaPlayerStatusComponent>(TEXT("Status"));

	// Rambo: 23, torn shirt, worn trousers, bare scraped forearm. The body's origin sits at the feet.
	Body = CreateDefaultSubobject<UGTAIndiaPrimitiveBodyComponent>(TEXT("RamboBody"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	Body->DutyRole = EGTAIndiaDutyRole::Rambo;
	Body->VariationSeed = 23;

	FireAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Fire"));
	FireAction->ValueType = EInputActionValueType::Boolean;

	ReloadAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Reload"));
	ReloadAction->ValueType = EInputActionValueType::Boolean;

	WeaponWheelAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_WeaponWheel"));
	WeaponWheelAction->ValueType = EInputActionValueType::Boolean;

	CycleWeaponAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_CycleWeapon"));
	CycleWeaponAction->ValueType = EInputActionValueType::Axis1D;

	// The base character owns DefaultMappingContext; combat keys are added to the same context so
	// there is still one mapping context to apply, clear and rebind later.
	if (DefaultMappingContext)
	{
		DefaultMappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
		DefaultMappingContext->MapKey(FireAction, EKeys::Gamepad_RightTrigger);

		DefaultMappingContext->MapKey(ReloadAction, EKeys::R);
		DefaultMappingContext->MapKey(ReloadAction, EKeys::Gamepad_FaceButton_Right);

		DefaultMappingContext->MapKey(WeaponWheelAction, EKeys::Tab);
		DefaultMappingContext->MapKey(WeaponWheelAction, EKeys::Gamepad_LeftShoulder);

		DefaultMappingContext->MapKey(CycleWeaponAction, EKeys::MouseWheelAxis);
		DefaultMappingContext->MapKey(CycleWeaponAction, EKeys::Gamepad_DPad_Right);
	}
}

void AGTAIndiaPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	// Started fires the first round; Triggered keeps a held trigger feeding automatic weapons.
	EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &AGTAIndiaPlayerCharacter::OnFireStarted);
	EnhancedInput->BindAction(FireAction, ETriggerEvent::Triggered, this, &AGTAIndiaPlayerCharacter::OnFireTriggered);
	EnhancedInput->BindAction(ReloadAction, ETriggerEvent::Started, this, &AGTAIndiaPlayerCharacter::OnReloadPressed);
	EnhancedInput->BindAction(WeaponWheelAction, ETriggerEvent::Started, this, &AGTAIndiaPlayerCharacter::OnWheelStarted);
	EnhancedInput->BindAction(WeaponWheelAction, ETriggerEvent::Completed, this, &AGTAIndiaPlayerCharacter::OnWheelCompleted);
	EnhancedInput->BindAction(CycleWeaponAction, ETriggerEvent::Triggered, this, &AGTAIndiaPlayerCharacter::OnCycleWeapon);
}

void AGTAIndiaPlayerCharacter::Look(const FInputActionValue& Value)
{
	if (Status && Status->IsWheelOpen())
	{
		// Mouse movement picks a wheel slot. Screen Y grows downwards, so the aim vector is (X, Y).
		Status->AddWheelAim(Value.Get<FVector2D>());
		return;
	}

	Super::Look(Value);
}

void AGTAIndiaPlayerCharacter::OnFireStarted()
{
	if (Status)
	{
		Status->TryFire();
	}
}

void AGTAIndiaPlayerCharacter::OnFireTriggered()
{
	if (Status)
	{
		Status->TryFire();
	}
}

void AGTAIndiaPlayerCharacter::OnReloadPressed()
{
	if (Status)
	{
		Status->StartReload();
	}
}

void AGTAIndiaPlayerCharacter::OnWheelStarted()
{
	if (Status)
	{
		Status->OpenWheel();
	}
}

void AGTAIndiaPlayerCharacter::OnWheelCompleted()
{
	if (Status)
	{
		Status->CloseWheelAndSelect();
	}
}

void AGTAIndiaPlayerCharacter::OnCycleWeapon(const FInputActionValue& Value)
{
	if (!Status || Status->IsWheelOpen())
	{
		return;
	}

	const float Axis = Value.Get<float>();
	if (FMath::Abs(Axis) > KINDA_SMALL_NUMBER)
	{
		Status->CycleWeapon(Axis > 0.f ? 1 : -1);
	}
}

void AGTAIndiaPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Body)
	{
		// Above a walk the body runs its walk cycle; below it breathes on the spot.
		Body->SetLocomotionSpeed(GetVelocity().Size2D());
	}

	// Remember how fast we were falling so Landed() can price the impact.
	if (const UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		if (Movement->IsFalling())
		{
			LastFallSpeed = FMath::Max(LastFallSpeed, -GetVelocity().Z);
		}
	}
}

void AGTAIndiaPlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// Below ~9 m/s nothing hurts: a jump or a kerb never costs health.
	const float Damage = FMath::Max(0.f, (LastFallSpeed - 900.f) * 0.06f);
	if (Damage > 1.f && Status)
	{
		Status->ApplyDamage(Damage, nullptr);
		UE_LOG(LogTemp, Log, TEXT("GTAIndia: fall damage %.0f from %.0f cm/s"), Damage, LastFallSpeed);
	}

	LastFallSpeed = 0.f;
}
