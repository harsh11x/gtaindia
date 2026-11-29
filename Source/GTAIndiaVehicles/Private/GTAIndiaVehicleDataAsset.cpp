// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaVehicleDataAsset.h"

UVehicleDataAsset::UVehicleDataAsset()
{
	DisplayName = NSLOCTEXT("GTAIndiaVehicles", "HatchbackDefaultName", "hatchback");
}

float UVehicleDataAsset::SampleTorqueNm(float EngineRpm) const
{
	if (TorqueCurve.Num() == 0)
	{
		return MaxEngineTorqueNm;
	}

	if (EngineRpm <= TorqueCurve[0].X)
	{
		return TorqueCurve[0].Y;
	}

	for (int32 Index = 1; Index < TorqueCurve.Num(); ++Index)
	{
		const FVector2D& High = TorqueCurve[Index];
		if (EngineRpm <= High.X)
		{
			const FVector2D& Low = TorqueCurve[Index - 1];
			const float Span = High.X - Low.X;
			const float Alpha = Span > KINDA_SMALL_NUMBER ? (EngineRpm - Low.X) / Span : 1.f;
			return FMath::Lerp(Low.Y, High.Y, Alpha);
		}
	}

	return TorqueCurve.Last().Y;
}

bool UVehicleDataAsset::Validate(FText& OutError) const
{
	auto Fail = [&OutError](const TCHAR* Message)
	{
		OutError = FText::FromString(Message);
		return false;
	};

	if (MassKg <= 0.f)
	{
		return Fail(TEXT("MassKg must be greater than zero"));
	}
	if (ChassisExtentCm.GetMin() <= 0.f)
	{
		return Fail(TEXT("ChassisExtentCm must be positive on every axis"));
	}
	if (GroundClearanceCm <= 0.f)
	{
		return Fail(TEXT("GroundClearanceCm must be positive"));
	}
	if (WheelRadiusCm <= 0.f || WheelWidthCm <= 0.f)
	{
		return Fail(TEXT("Wheel radius and width must be positive"));
	}
	if (WheelBaseCm <= 0.f || TrackWidthCm <= 0.f)
	{
		return Fail(TEXT("Wheelbase and track width must be positive"));
	}
	if (SuspensionRestLengthCm <= 0.f || SuspensionStiffnessN <= 0.f || SuspensionDampingNs < 0.f)
	{
		return Fail(TEXT("Suspension needs a positive rest length and spring rate"));
	}
	if (MaxEngineTorqueNm <= 0.f)
	{
		return Fail(TEXT("MaxEngineTorqueNm must be positive"));
	}
	if (TorqueCurve.Num() < 2)
	{
		return Fail(TEXT("TorqueCurve needs at least two points"));
	}
	for (int32 Index = 1; Index < TorqueCurve.Num(); ++Index)
	{
		if (TorqueCurve[Index].X <= TorqueCurve[Index - 1].X)
		{
			return Fail(TEXT("TorqueCurve RPM values must be strictly increasing"));
		}
	}
	if (GearRatios.Num() == 0)
	{
		return Fail(TEXT("GearRatios must contain at least one gear"));
	}
	for (int32 Index = 0; Index < GearRatios.Num(); ++Index)
	{
		if (GearRatios[Index] <= 0.f)
		{
			return Fail(TEXT("Every gear ratio must be positive"));
		}
		if (Index > 0 && GearRatios[Index] >= GearRatios[Index - 1])
		{
			return Fail(TEXT("Gear ratios must strictly descend from first to top"));
		}
	}
	if (ReverseGearRatio <= 0.f || FinalDriveRatio <= 0.f)
	{
		return Fail(TEXT("Reverse and final drive ratios must be positive"));
	}
	if (MaxRpm <= IdleRpm)
	{
		return Fail(TEXT("MaxRpm must be above IdleRpm"));
	}
	if (UpShiftRpm <= DownShiftRpm)
	{
		return Fail(TEXT("UpShiftRpm must be above DownShiftRpm"));
	}
	if (MaxSpeedKph <= 0.f)
	{
		return Fail(TEXT("MaxSpeedKph must be positive"));
	}
	if (MaxSteeringAngleDeg <= 0.f || SteeringRateDegPerSec <= 0.f)
	{
		return Fail(TEXT("Steering needs a positive angle and rate"));
	}
	if (ChaseCameraDistanceCm <= 0.f)
	{
		return Fail(TEXT("ChaseCameraDistanceCm must be positive"));
	}

	OutError = FText::GetEmpty();
	return true;
}
