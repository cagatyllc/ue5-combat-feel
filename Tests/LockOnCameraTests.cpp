// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "LockOnCamera.h"
#include "TestHarness.h"

using namespace CombatFeelMath;

TEST_CASE("angles normalise into -180..180")
{
	CHECK_NEAR(NormalizeAngle(190.0), -170.0, 1e-9);
	CHECK_NEAR(NormalizeAngle(-190.0), 170.0, 1e-9);
	CHECK_NEAR(NormalizeAngle(180.0), 180.0, 1e-9);
	CHECK_NEAR(NormalizeAngle(-180.0), 180.0, 1e-9);
	CHECK_NEAR(NormalizeAngle(720.0 + 45.0), 45.0, 1e-9);
	CHECK_NEAR(DeltaAngle(170.0, -170.0), 20.0, 1e-9);
}

TEST_CASE("desired yaw points at the target")
{
	FLockOnCameraRules Rules;
	Rules.PitchOffset = 0.0;
	Rules.NearPitchBoost = 0.0;
	const FLookRotation Look = GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(0, 500, 0), Rules);
	CHECK_NEAR(Look.Yaw, 90.0, 1e-9);
	CHECK_NEAR(Look.Pitch, 0.0, 1e-9);
}

TEST_CASE("pitch offset and limits are applied")
{
	FLockOnCameraRules Rules;
	Rules.NearPitchBoost = 0.0;
	Rules.PitchOffset = -10.0;
	CHECK_NEAR(GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(1000, 0, 0), Rules).Pitch, -10.0, 1e-9);

	// A target far overhead would need 80+ degrees; the limit keeps it sane.
	CHECK_NEAR(GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(100, 0, 2000), Rules).Pitch, Rules.MaxPitch, 1e-9);
	CHECK_NEAR(GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(100, 0, -2000), Rules).Pitch, Rules.MinPitch, 1e-9);
}

TEST_CASE("close targets tilt the camera further down")
{
	const FLockOnCameraRules Rules;
	const double Near = GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(200, 0, 0), Rules).Pitch;
	const double Mid = GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(575, 0, 0), Rules).Pitch;
	const double Far = GetDesiredLookRotation(FVec3(0, 0, 0), FVec3(1500, 0, 0), Rules).Pitch;
	CHECK_NEAR(Near, Rules.PitchOffset + Rules.NearPitchBoost, 1e-9);
	CHECK_NEAR(Far, Rules.PitchOffset, 1e-9);
	CHECK(Near < Mid && Mid < Far);
}

TEST_CASE("turning takes the short way round")
{
	FLockOnCameraRules Rules;
	Rules.TurnSpeed = 10.0;
	const FLookRotation Next = StepLookRotation({ 0.0, 170.0 }, { 0.0, -170.0 }, Rules, 1.0 / 60.0);
	// Moving from 170 towards -170 should go up through 180, not down through 0.
	CHECK(Next.Yaw > 170.0 || Next.Yaw < -170.0);
}

TEST_CASE("turning speed does not depend on frame rate")
{
	FLockOnCameraRules Rules;
	Rules.TurnSpeed = 8.0;
	const FLookRotation Target = { -20.0, 60.0 };

	FLookRotation At30 = { 0.0, 0.0 };
	for (int Frame = 0; Frame < 15; ++Frame)
	{
		At30 = StepLookRotation(At30, Target, Rules, 1.0 / 30.0);
	}

	FLookRotation At144 = { 0.0, 0.0 };
	for (int Frame = 0; Frame < 72; ++Frame)
	{
		At144 = StepLookRotation(At144, Target, Rules, 1.0 / 144.0);
	}

	CHECK_NEAR(At30.Yaw, At144.Yaw, 1e-6);
	CHECK_NEAR(At30.Pitch, At144.Pitch, 1e-6);
	CHECK(At30.Yaw < 60.0);
}

TEST_CASE("zero turn speed snaps straight to the target")
{
	FLockOnCameraRules Rules;
	Rules.TurnSpeed = 0.0;
	const FLookRotation Next = StepLookRotation({ 0.0, 0.0 }, { -15.0, 120.0 }, Rules, 1.0 / 60.0);
	CHECK_NEAR(Next.Yaw, 120.0, 1e-9);
	CHECK_NEAR(Next.Pitch, -15.0, 1e-9);
}
