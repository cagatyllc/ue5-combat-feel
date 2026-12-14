// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "CombatCameraModifier.h"

#include "Camera/CameraTypes.h"

void UCombatCameraModifier::AddTrauma(float Amount)
{
	Shake.AddTrauma(Amount);
}

void UCombatCameraModifier::AddKick(float PitchDegrees, float YawDegrees)
{
	const CombatFeelMath::FKickSettings Settings = MakeKickSettings();
	PitchKick.AddImpulse(CombatFeelMath::KickImpulseForPeak(PitchDegrees, Settings));
	YawKick.AddImpulse(CombatFeelMath::KickImpulseForPeak(YawDegrees, Settings));
}

void UCombatCameraModifier::AddDirectionalKick(FVector WorldDirection, float Degrees)
{
	const FVector Direction = WorldDirection.GetSafeNormal();
	if (Direction.IsZero())
	{
		return;
	}

	const FRotationMatrix View(LastViewRotation);
	const double Right = FVector::DotProduct(Direction, View.GetUnitAxis(EAxis::Y));
	const double Up = FVector::DotProduct(Direction, View.GetUnitAxis(EAxis::Z));
	const double Forward = FVector::DotProduct(Direction, View.GetUnitAxis(EAxis::X));

	// A push towards the camera tips the view up, as if the head snapped back.
	FVector2D Kick(Up - Forward, Right);
	if (Kick.SizeSquared() > 1.0)
	{
		Kick.Normalize();
	}
	AddKick(static_cast<float>(Kick.X) * Degrees, static_cast<float>(Kick.Y) * Degrees);
}

bool UCombatCameraModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ModifyCamera(DeltaTime, InOutPOV);

	LastViewRotation = InOutPOV.Rotation;

	const CombatFeelMath::FTraumaShakeSettings ShakeSettings = MakeShakeSettings();
	const CombatFeelMath::FKickSettings KickSettings = MakeKickSettings();
	Shake.Tick(DeltaTime, ShakeSettings);
	PitchKick.Tick(DeltaTime, KickSettings);
	YawKick.Tick(DeltaTime, KickSettings);

	const CombatFeelMath::FShakeOffset Offset = Shake.GetOffset(ShakeSettings);
	const float Scale = Alpha * FMath::Max(IntensityScale, 0.f);
	InOutPOV.Rotation.Pitch += (Offset.Pitch + PitchKick.GetValue()) * Scale;
	InOutPOV.Rotation.Yaw += (Offset.Yaw + YawKick.GetValue()) * Scale;
	InOutPOV.Rotation.Roll += Offset.Roll * Scale;

	// Let any modifiers after this one run too.
	return false;
}

CombatFeelMath::FTraumaShakeSettings UCombatCameraModifier::MakeShakeSettings() const
{
	CombatFeelMath::FTraumaShakeSettings Settings;
	Settings.MaxPitch = MaxPitch;
	Settings.MaxYaw = MaxYaw;
	Settings.MaxRoll = MaxRoll;
	Settings.Frequency = Frequency;
	Settings.Decay = TraumaDecay;
	Settings.Exponent = TraumaExponent;
	return Settings;
}

CombatFeelMath::FKickSettings UCombatCameraModifier::MakeKickSettings() const
{
	CombatFeelMath::FKickSettings Settings;
	Settings.Stiffness = KickStiffness;
	Settings.DampingRatio = KickDamping;
	return Settings;
}
