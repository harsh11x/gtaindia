// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaPlayerStatusComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

namespace
{
	FGTAIndiaWeaponDef MakeWeapon(
		const TCHAR* DisplayName,
		const TCHAR* ShortName,
		int32 MagazineSize,
		int32 Reserve,
		float Damage,
		int32 Pellets,
		float RoundsPerMinute,
		float RangeM,
		float Spread,
		float ReloadSeconds,
		bool bAutomatic)
	{
		FGTAIndiaWeaponDef Def;
		Def.DisplayName = DisplayName;
		Def.ShortName = ShortName;
		Def.MagazineSize = MagazineSize;
		Def.ReserveAmmo = Reserve;
		Def.DamagePerRound = Damage;
		Def.Pellets = Pellets;
		Def.RoundsPerMinute = RoundsPerMinute;
		Def.RangeM = RangeM;
		Def.SpreadDegrees = Spread;
		Def.ReloadSeconds = ReloadSeconds;
		Def.bAutomatic = bAutomatic;
		return Def;
	}

	/** Heat needed for each star, index = star count. */
	const int32 WantedThresholds[] = {0, 40, 100, 180, 280, 400};
}

UGTAIndiaPlayerStatusComponent::UGTAIndiaPlayerStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	// Five invented, generic firearms. Slots run in this order around the weapon wheel.
	Definitions.Add(MakeWeapon(TEXT("Service Pistol"), TEXT("PST"), 12, 72, 24.f, 1, 320.f, 55.f, 1.0f, 1.6f, false));
	Definitions.Add(MakeWeapon(TEXT(".38 Revolver"), TEXT("REV"), 6, 36, 52.f, 1, 170.f, 50.f, 1.4f, 2.2f, false));
	Definitions.Add(MakeWeapon(TEXT("Compact SMG"), TEXT("SMG"), 30, 180, 15.f, 1, 820.f, 45.f, 2.4f, 2.0f, true));
	Definitions.Add(MakeWeapon(TEXT("Pump Shotgun"), TEXT("SHG"), 8, 40, 11.f, 8, 90.f, 22.f, 6.0f, 2.8f, false));
	Definitions.Add(MakeWeapon(TEXT("Patrol Rifle"), TEXT("RFL"), 30, 150, 31.f, 1, 560.f, 90.f, 1.1f, 2.3f, true));

	Magazines.Init(0, Definitions.Num());
	Reserves.Init(0, Definitions.Num());
	for (int32 Index = 0; Index < Definitions.Num(); ++Index)
	{
		Magazines[Index] = Definitions[Index].MagazineSize;
		Reserves[Index] = Definitions[Index].ReserveAmmo;
	}

	Health = MaxHealth;
	Armour = FMath::Min(50.f, MaxArmour);
}

void UGTAIndiaPlayerStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = FMath::Clamp(Health, 0.f, MaxHealth);
}

void UGTAIndiaPlayerStatusComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bReloading && GetWorld() && GetWorld()->GetTimeSeconds() >= ReloadEndTime)
	{
		FinishReload();
	}

	TimeSinceCrime += DeltaTime;
	if (TimeSinceCrime > CrimeCooldownSeconds && WantedHeat > 0)
	{
		WantedHeat = FMath::Max(0, WantedHeat - FMath::RoundToInt(HeatDecayPerSecond * DeltaTime));
	}
}

// -------------------------------------------------------------------- vitals

void UGTAIndiaPlayerStatusComponent::ApplyDamage(float Amount, AActor* Causer)
{
	if (bDead || Amount <= 0.f)
	{
		return;
	}

	float NewHealth = Health;
	float NewArmour = Armour;
	ComputeDamageSplit(Health, Armour, Amount, ArmourShare, NewHealth, NewArmour);
	Health = NewHealth;
	Armour = NewArmour;

	if (Health <= 0.f)
	{
		Health = 0.f;
		bDead = true;
		UE_LOG(LogTemp, Warning, TEXT("GTAIndia: player died (last damage from %s)"),
			Causer ? *Causer->GetName() : TEXT("unknown"));
	}
}

void UGTAIndiaPlayerStatusComponent::ComputeDamageSplit(float InHealth, float InArmour, float Damage, float ArmourShare,
	float& OutHealth, float& OutArmour)
{
	const float Soak = FMath::Clamp(ArmourShare, 0.f, 1.f) * Damage;
	const float Absorbed = FMath::Min(InArmour, Soak);
	OutArmour = FMath::Max(0.f, InArmour - Absorbed);
	OutHealth = FMath::Max(0.f, InHealth - (Damage - Absorbed));
}

void UGTAIndiaPlayerStatusComponent::Heal(float Amount)
{
	if (!bDead)
	{
		Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
	}
}

void UGTAIndiaPlayerStatusComponent::RestoreArmour(float Amount)
{
	Armour = FMath::Clamp(Armour + Amount, 0.f, MaxArmour);
}

// -------------------------------------------------------------------- wanted

int32 UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(int32 Heat)
{
	int32 Level = 0;
	for (int32 Index = 1; Index < UE_ARRAY_COUNT(WantedThresholds); ++Index)
	{
		if (Heat >= WantedThresholds[Index])
		{
			Level = Index;
		}
	}
	return Level;
}

void UGTAIndiaPlayerStatusComponent::ReportCrime(int32 Heat)
{
	if (Heat <= 0)
	{
		return;
	}
	WantedHeat = FMath::Min(WantedHeat + Heat, 999);
	TimeSinceCrime = 0.f;
}

// -------------------------------------------------------------------- weapons

FString UGTAIndiaPlayerStatusComponent::GetWeaponName(int32 Index) const
{
	return Definitions.IsValidIndex(Index) ? Definitions[Index].DisplayName : FString();
}

FString UGTAIndiaPlayerStatusComponent::GetWeaponShortName(int32 Index) const
{
	return Definitions.IsValidIndex(Index) ? Definitions[Index].ShortName : FString();
}

int32 UGTAIndiaPlayerStatusComponent::GetAmmoInMagazine() const
{
	return Magazines.IsValidIndex(CurrentWeapon) ? Magazines[CurrentWeapon] : 0;
}

int32 UGTAIndiaPlayerStatusComponent::GetReserveAmmo() const
{
	return Reserves.IsValidIndex(CurrentWeapon) ? Reserves[CurrentWeapon] : 0;
}

int32 UGTAIndiaPlayerStatusComponent::GetMagazineSize() const
{
	return Definitions.IsValidIndex(CurrentWeapon) ? Definitions[CurrentWeapon].MagazineSize : 0;
}

float UGTAIndiaPlayerStatusComponent::GetReloadFraction() const
{
	if (!bReloading || !GetWorld())
	{
		return 0.f;
	}
	const float Span = ReloadEndTime - ReloadStartTime;
	if (Span <= KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}
	return FMath::Clamp((GetWorld()->GetTimeSeconds() - ReloadStartTime) / Span, 0.f, 1.f);
}

const FGTAIndiaWeaponDef& UGTAIndiaPlayerStatusComponent::CurrentDefinition() const
{
	static const FGTAIndiaWeaponDef Fallback;
	return Definitions.IsValidIndex(CurrentWeapon) ? Definitions[CurrentWeapon] : Fallback;
}

void UGTAIndiaPlayerStatusComponent::SelectWeapon(int32 Index)
{
	if (!Definitions.IsValidIndex(Index) || bDead)
	{
		return;
	}

	if (bReloading)
	{
		// Dropping a reload midway keeps the rounds that were already in the magazine.
		bReloading = false;
	}

	CurrentWeapon = Index;
	if (Magazines[CurrentWeapon] <= 0 && Reserves[CurrentWeapon] > 0)
	{
		StartReload();
	}
}

void UGTAIndiaPlayerStatusComponent::CycleWeapon(int32 Delta)
{
	if (Definitions.Num() == 0 || Delta == 0)
	{
		return;
	}

	const int32 Count = Definitions.Num();
	const int32 Next = ((CurrentWeapon + Delta) % Count + Count) % Count;
	SelectWeapon(Next);
}

void UGTAIndiaPlayerStatusComponent::StartReload()
{
	if (bDead || bReloading)
	{
		return;
	}

	const FGTAIndiaWeaponDef& Def = CurrentDefinition();
	if (Magazines[CurrentWeapon] >= Def.MagazineSize || Reserves[CurrentWeapon] <= 0)
	{
		return;
	}

	bReloading = true;
	ReloadStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	ReloadEndTime = ReloadStartTime + Def.ReloadSeconds;
	UE_LOG(LogTemp, Verbose, TEXT("GTAIndia: reloading %s"), *Def.DisplayName);
}

void UGTAIndiaPlayerStatusComponent::ComputeReload(int32 InMagazine, int32 Reserve, int32 MagazineSize, int32& OutMagazine, int32& OutReserve)
{
	const int32 Needed = FMath::Max(0, MagazineSize - InMagazine);
	const int32 Taken = FMath::Min(Needed, Reserve);
	OutMagazine = InMagazine + Taken;
	OutReserve = Reserve - Taken;
}

void UGTAIndiaPlayerStatusComponent::FinishReload()
{
	bReloading = false;

	const int32 Size = GetMagazineSize();
	int32 NewMag = 0;
	int32 NewReserve = 0;
	ComputeReload(Magazines[CurrentWeapon], Reserves[CurrentWeapon], Size, NewMag, NewReserve);
	Magazines[CurrentWeapon] = NewMag;
	Reserves[CurrentWeapon] = NewReserve;
}

bool UGTAIndiaPlayerStatusComponent::TryFire()
{
	UWorld* World = GetWorld();
	if (!World || bDead || bReloading || bWheelOpen)
	{
		return false;
	}

	const FGTAIndiaWeaponDef& Def = CurrentDefinition();
	const float Now = World->GetTimeSeconds();
	if (Now < NextFireTime)
	{
		return false;
	}

	if (Magazines[CurrentWeapon] <= 0)
	{
		// Empty click starts a reload instead of wasting the press.
		StartReload();
		return false;
	}

	const AActor* Owner = GetOwner();
	const APawn* Pawn = Cast<APawn>(Owner);
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	--Magazines[CurrentWeapon];
	NextFireTime = Now + 60.f / FMath::Max(1.f, Def.RoundsPerMinute);
	TimeSinceCrime = 0.f;
	ReportCrime(HeatPerCrime);
	LastShotTime = Now;
	LastShotStart = ViewLocation;

	for (int32 Pellet = 0; Pellet < FMath::Max(1, Def.Pellets); ++Pellet)
	{
		FireOneShot(Def, ViewLocation, ViewRotation);
	}
	return true;
}

void UGTAIndiaPlayerStatusComponent::FireOneShot(const FGTAIndiaWeaponDef& Def, const FVector& ViewLocation, const FRotator& ViewRotation)
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World)
	{
		return;
	}

	const float Spread = FMath::Max(0.f, Def.SpreadDegrees);
	FRotator ShotRotation = ViewRotation;
	if (Spread > 0.f)
	{
		ShotRotation.Yaw += FMath::FRandRange(-Spread, Spread);
		ShotRotation.Pitch += FMath::FRandRange(-Spread, Spread);
	}

	const FVector TraceEnd = ViewLocation + ShotRotation.Vector() * Def.RangeM * 100.f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaWeaponTrace), false, Owner);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, Params))
	{
		LastShotEnd = Hit.ImpactPoint;
		ReportCrime(0);

		if (UPrimitiveComponent* Component = Hit.GetComponent())
		{
			if (Component->IsSimulatingPhysics(Hit.BoneName))
			{
				const FVector Impulse = ShotRotation.Vector() * Def.DamagePerRound * 60.f;
				Component->AddImpulseAtLocation(Impulse, Hit.ImpactPoint, Hit.BoneName);
			}
		}
	}
	else
	{
		LastShotEnd = TraceEnd;
	}
}

// -------------------------------------------------------------------- wheel

int32 UGTAIndiaPlayerStatusComponent::WheelSlotForAim(const FVector2D& Aim, int32 SlotCount)
{
	if (SlotCount <= 0)
	{
		return 0;
	}

	if (Aim.IsNearlyZero())
	{
		return 0;
	}

	// Slot 0 sits at the top (screen up is -Y) and slots run clockwise.
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(Aim.Y, Aim.X)) + 90.f;
	const float Sector = 360.f / static_cast<float>(SlotCount);
	const int32 Slot = FMath::FloorToInt((AngleDegrees + Sector * 0.5f) / Sector);
	return ((Slot % SlotCount) + SlotCount) % SlotCount;
}

void UGTAIndiaPlayerStatusComponent::OpenWheel()
{
	if (bDead)
	{
		return;
	}
	bWheelOpen = true;
	WheelSelection = CurrentWeapon;
	WheelAim = FVector2D::ZeroVector;
}

void UGTAIndiaPlayerStatusComponent::AddWheelAim(const FVector2D& AimDelta)
{
	if (!bWheelOpen)
	{
		return;
	}

	WheelAim += AimDelta;
	if (WheelAim.SizeSquared() > 4.f)
	{
		WheelSelection = WheelSlotForAim(WheelAim, Definitions.Num());
	}
}

void UGTAIndiaPlayerStatusComponent::CloseWheelAndSelect()
{
	if (!bWheelOpen)
	{
		return;
	}
	bWheelOpen = false;
	SelectWeapon(WheelSelection);
}

void UGTAIndiaPlayerStatusComponent::CancelWheel()
{
	bWheelOpen = false;
}

// -------------------------------------------------------------------- HUD

bool UGTAIndiaPlayerStatusComponent::GetLastShot(FVector& OutStart, FVector& OutEnd, float& OutAgeSeconds) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	OutAgeSeconds = World->GetTimeSeconds() - LastShotTime;
	OutStart = LastShotStart;
	OutEnd = LastShotEnd;
	return OutAgeSeconds >= 0.f && OutAgeSeconds < 0.08f;
}
