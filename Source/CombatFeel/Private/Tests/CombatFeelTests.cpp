// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// The same math the CMake tests cover, checked again from inside the engine
// with Unreal's own vector and rotator types. Run them from the Session
// Frontend (Automation tab, filter "CombatFeel") or from the command line:
//
//   UnrealEditor-Cmd YourGame.uproject -ExecCmds="Automation RunTests CombatFeel; Quit" -unattended -nullrhi

#include "CombatFeelConversions.h"
#include "CombatFeelProfile.h"
#include "CombatMath/CameraShake.h"
#include "CombatMath/HitDirection.h"
#include "CombatMath/HitStop.h"
#include "CombatMath/LockOnCamera.h"
#include "CombatMath/TargetSelection.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using CombatFeel::ToMath;

// A macro rather than a constant because the flags type changed in UE 5.5.
#define COMBATFEEL_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeelLockOnTest, "CombatFeel.LockOn.PicksTargetInView", COMBATFEEL_TEST_FLAGS)

bool FCombatFeelLockOnTest::RunTest(const FString& Parameters)
{
	// Camera looking along a rotated direction, to make sure Unreal's rotator
	// convention and the math agree on which way is right.
	const FRotator ViewRotation(0.0, 30.0, 0.0);
	const FVector Origin(100.0, -50.0, 90.0);
	const CombatFeelMath::FLockOnView View = { ToMath(Origin), ToMath(ViewRotation.Vector()) };

	const FVector Ahead = Origin + ViewRotation.Vector() * 800.0;
	const FVector Behind = Origin - ViewRotation.Vector() * 300.0;
	const FVector RightOfAhead = Ahead + FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::Y) * 300.0;

	const CombatFeelMath::FVec3 Points[] = { ToMath(Behind), ToMath(RightOfAhead), ToMath(Ahead) };
	TestEqual(TEXT("Best target is the one straight ahead"), CombatFeelMath::PickBestTarget(View, Points, nullptr, 3, CombatFeelMath::FLockOnRules()), 2);

	const CombatFeelMath::FViewAngles Angles = CombatFeelMath::GetViewAngles(View, ToMath(RightOfAhead));
	TestTrue(TEXT("A point to the camera's right has positive X"), Angles.X > 0.0);

	const CombatFeelMath::FViewAngles Current = CombatFeelMath::GetViewAngles(View, ToMath(Ahead));
	const CombatFeelMath::FViewAngles Others[] = { Angles };
	TestEqual(TEXT("Flicking right finds it"), CombatFeelMath::PickSwitchTarget(Current, Others, 1, 1.0, 0.0), 0);
	TestEqual(TEXT("Flicking left finds nothing"), CombatFeelMath::PickSwitchTarget(Current, Others, 1, -1.0, 0.0), -1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeelLookAtTest, "CombatFeel.LockOn.LookRotationMatchesRotator", COMBATFEEL_TEST_FLAGS)

bool FCombatFeelLookAtTest::RunTest(const FString& Parameters)
{
	CombatFeelMath::FLockOnCameraRules Rules;
	Rules.PitchOffset = 0.0;
	Rules.NearPitchBoost = 0.0;
	Rules.MinPitch = -89.0;
	Rules.MaxPitch = 89.0;

	const FVector From(0.0, 0.0, 0.0);
	const FVector To(400.0, -700.0, 250.0);
	const CombatFeelMath::FLookRotation Look = CombatFeelMath::GetDesiredLookRotation(ToMath(From), ToMath(To), Rules);
	const FRotator Expected = (To - From).Rotation();

	TestEqual(TEXT("Yaw matches FVector::Rotation"), Look.Yaw, static_cast<double>(Expected.Yaw), 1e-3);
	TestEqual(TEXT("Pitch matches FVector::Rotation"), Look.Pitch, static_cast<double>(Expected.Pitch), 1e-3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeelHitStopTest, "CombatFeel.HitStop.HoldsThenRecovers", COMBATFEEL_TEST_FLAGS)

bool FCombatFeelHitStopTest::RunTest(const FString& Parameters)
{
	CombatFeelMath::FHitStopRequest Request;
	Request.Duration = 0.1f;
	Request.TimeDilation = 0.01f;
	Request.BlendOut = 0.05f;

	CombatFeelMath::FHitStopState State;
	CombatFeelMath::AddHitStop(State, Request);
	TestEqual(TEXT("Frozen right away"), CombatFeelMath::GetHitStopDilation(State), 0.01f, 1e-5f);

	float Dilation = 0.f;
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Dilation = CombatFeelMath::TickHitStop(State, 1.f / 120.f);
	}
	TestEqual(TEXT("Back to full speed after 0.25 s"), Dilation, 1.f, 1e-5f);
	TestFalse(TEXT("Finished"), State.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeelHitSideTest, "CombatFeel.Reaction.HitSideMatchesActorAxes", COMBATFEEL_TEST_FLAGS)

bool FCombatFeelHitSideTest::RunTest(const FString& Parameters)
{
	// A victim turned to face 135 degrees, hit from each of its own sides.
	const FRotator Facing(0.0, 135.0, 0.0);
	const FRotationMatrix Axes(Facing);
	const FVector Forward = Axes.GetUnitAxis(EAxis::X);
	const FVector Right = Axes.GetUnitAxis(EAxis::Y);

	TestTrue(TEXT("Front"), CombatFeelMath::GetHitSide(ToMath(Forward), ToMath(Forward * 300.0)) == CombatFeelMath::EHitSide::Front);
	TestTrue(TEXT("Back"), CombatFeelMath::GetHitSide(ToMath(Forward), ToMath(-Forward * 300.0)) == CombatFeelMath::EHitSide::Back);
	TestTrue(TEXT("Right"), CombatFeelMath::GetHitSide(ToMath(Forward), ToMath(Right * 300.0)) == CombatFeelMath::EHitSide::Right);
	TestTrue(TEXT("Left"), CombatFeelMath::GetHitSide(ToMath(Forward), ToMath(-Right * 300.0)) == CombatFeelMath::EHitSide::Left);

	FDirectionalMontages Empty;
	TestNull(TEXT("No montages means no reaction"), Empty.Get(ECombatHitSide::Left));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeelShakeTest, "CombatFeel.Camera.ShakeFadesOut", COMBATFEEL_TEST_FLAGS)

bool FCombatFeelShakeTest::RunTest(const FString& Parameters)
{
	const CombatFeelMath::FTraumaShakeSettings Settings;
	CombatFeelMath::FTraumaShake Shake;
	Shake.AddTrauma(0.8f);

	bool bMoved = false;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Shake.Tick(1.f / 60.f, Settings);
		const CombatFeelMath::FShakeOffset Offset = Shake.GetOffset(Settings);
		bMoved |= !FMath::IsNearlyZero(Offset.Yaw);
		TestTrue(TEXT("Yaw within limit"), FMath::Abs(Offset.Yaw) <= Settings.MaxYaw);
	}
	TestTrue(TEXT("The camera moved at some point"), bMoved);
	TestEqual(TEXT("Trauma is gone after two seconds"), Shake.GetTrauma(), 0.f);
	return true;
}

#undef COMBATFEEL_TEST_FLAGS

#endif
