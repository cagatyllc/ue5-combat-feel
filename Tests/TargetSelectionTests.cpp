// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "TargetSelection.h"
#include "TestHarness.h"

using namespace CombatFeelMath;

namespace
{
	FLockOnView LookingDownX()
	{
		return { FVec3(0, 0, 0), FVec3(1, 0, 0) };
	}
}

TEST_CASE("target straight ahead scores higher than one off to the side")
{
	const FLockOnRules Rules;
	const double Ahead = ScoreTarget(LookingDownX(), FVec3(800, 0, 0), Rules);
	const double Aside = ScoreTarget(LookingDownX(), FVec3(800, 400, 0), Rules);
	CHECK(Ahead > Aside);
	CHECK(Aside >= 0.0);
}

TEST_CASE("targets outside the cone or out of range are rejected")
{
	FLockOnRules Rules;
	Rules.MaxAngle = 45.0;
	Rules.MaxDistance = 1000.0;
	CHECK(ScoreTarget(LookingDownX(), FVec3(-500, 0, 0), Rules) < 0.0);
	CHECK(ScoreTarget(LookingDownX(), FVec3(500, 600, 0), Rules) < 0.0);
	CHECK(ScoreTarget(LookingDownX(), FVec3(1200, 0, 0), Rules) < 0.0);
	CHECK(ScoreTarget(LookingDownX(), FVec3(999, 0, 0), Rules) >= 0.0);
}

TEST_CASE("distance weight decides between centred-and-far and close-but-aside")
{
	const FVec3 Far(1500, 0, 0);
	const FVec3 Near(300, 200, 0);

	FLockOnRules Centre;
	Centre.DistanceWeight = 0.0;
	CHECK(ScoreTarget(LookingDownX(), Far, Centre) > ScoreTarget(LookingDownX(), Near, Centre));

	FLockOnRules Nearest;
	Nearest.DistanceWeight = 1.0;
	CHECK(ScoreTarget(LookingDownX(), Near, Nearest) > ScoreTarget(LookingDownX(), Far, Nearest));
}

TEST_CASE("score stays between 0 and 1 without priority")
{
	const FLockOnRules Rules;
	for (int X = 50; X <= 1800; X += 250)
	{
		for (int Y = -1500; Y <= 1500; Y += 250)
		{
			const double Score = ScoreTarget(LookingDownX(), FVec3(X, Y, 0), Rules);
			CHECK(Score < 0.0 || (Score >= 0.0 && Score <= 1.0));
		}
	}
}

TEST_CASE("priority lets a boss win over a better placed minion")
{
	const FLockOnRules Rules;
	const FVec3 Points[] = { FVec3(600, 0, 0), FVec3(900, 300, 0) };
	const double NoPriority[] = { 0.0, 0.0 };
	const double BossSecond[] = { 0.0, 0.5 };
	CHECK(PickBestTarget(LookingDownX(), Points, NoPriority, 2, Rules) == 0);
	CHECK(PickBestTarget(LookingDownX(), Points, BossSecond, 2, Rules) == 1);
	CHECK(PickBestTarget(LookingDownX(), Points, nullptr, 2, Rules) == 0);
}

TEST_CASE("pick best returns -1 when nothing qualifies")
{
	const FLockOnRules Rules;
	const FVec3 Behind[] = { FVec3(-300, 0, 0), FVec3(-800, 100, 0) };
	CHECK(PickBestTarget(LookingDownX(), Behind, nullptr, 2, Rules) == -1);
	CHECK(PickBestTarget(LookingDownX(), Behind, nullptr, 0, Rules) == -1);
}

TEST_CASE("a non-normalised camera forward gives the same answer")
{
	const FLockOnRules Rules;
	const FLockOnView Long = { FVec3(0, 0, 0), FVec3(25, 0, 0) };
	CHECK_NEAR(ScoreTarget(Long, FVec3(700, 120, 0), Rules), ScoreTarget(LookingDownX(), FVec3(700, 120, 0), Rules), 1e-9);
}

TEST_CASE("view angles put right and up on the positive side")
{
	const FViewAngles Right = GetViewAngles(LookingDownX(), FVec3(100, 100, 0));
	CHECK_NEAR(Right.X, 45.0, 1e-9);
	CHECK_NEAR(Right.Y, 0.0, 1e-9);

	const FViewAngles Up = GetViewAngles(LookingDownX(), FVec3(100, 0, 100));
	CHECK_NEAR(Up.X, 0.0, 1e-9);
	CHECK_NEAR(Up.Y, 45.0, 1e-9);
}

TEST_CASE("view angles wrap around behind the camera")
{
	const FLockOnView FacingBack = { FVec3(0, 0, 0), FVec3(-1, 0.001, 0) };
	const FViewAngles Angles = GetViewAngles(FacingBack, FVec3(-100, -1, 0));
	CHECK(std::fabs(Angles.X) < 2.0);
}

TEST_CASE("flicking right picks the nearest target to the right")
{
	const FViewAngles Current = { 0, 0 };
	const FViewAngles Candidates[] = { { -20, 0 }, { 35, 0 }, { 15, 2 }, { 60, -5 } };
	CHECK(PickSwitchTarget(Current, Candidates, 4, 1.0, 0.0) == 2);
	CHECK(PickSwitchTarget(Current, Candidates, 4, -1.0, 0.0) == 0);
}

TEST_CASE("flick ignores targets outside its cone and returns -1 for empty directions")
{
	const FViewAngles Current = { 0, 0 };
	const FViewAngles Candidates[] = { { 0, 30 }, { -25, 0 } };
	CHECK(PickSwitchTarget(Current, Candidates, 2, 1.0, 0.0) == -1);
	CHECK(PickSwitchTarget(Current, Candidates, 2, 0.0, 1.0) == 0);
	CHECK(PickSwitchTarget(Current, Candidates, 2, 0.0, 0.0) == -1);
}

TEST_CASE("a target straight along the flick beats a closer one at the edge")
{
	const FViewAngles Current = { 0, 0 };
	// 18 degrees away along the flick vs 14 degrees away at about 55 degrees off.
	const FViewAngles Candidates[] = { { 18, 0 }, { 8, 11.5 } };
	CHECK(PickSwitchTarget(Current, Candidates, 2, 1.0, 0.0) == 0);
}

TEST_CASE("lock breaks on distance or after the sight grace period")
{
	const FLockOnBreakRules Rules;
	CHECK(!ShouldBreakLock(1000.0, 0.0, Rules));
	CHECK(ShouldBreakLock(Rules.BreakDistance + 1.0, 0.0, Rules));
	CHECK(!ShouldBreakLock(1000.0, Rules.LostSightGrace, Rules));
	CHECK(ShouldBreakLock(1000.0, Rules.LostSightGrace + 0.01, Rules));
}
