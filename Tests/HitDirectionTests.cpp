// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "HitDirection.h"
#include "TestHarness.h"

using namespace CombatFeelMath;

namespace
{
	const FVec3 FacingX(1, 0, 0);
}

TEST_CASE("hit angle is signed with the right side positive")
{
	CHECK_NEAR(GetHitAngle(FacingX, FVec3(1, 0, 0)), 0.0, 1e-9);
	CHECK_NEAR(GetHitAngle(FacingX, FVec3(0, 1, 0)), 90.0, 1e-9);
	CHECK_NEAR(GetHitAngle(FacingX, FVec3(0, -1, 0)), -90.0, 1e-9);
	CHECK_NEAR(std::fabs(GetHitAngle(FacingX, FVec3(-1, 0, 0))), 180.0, 1e-9);
}

TEST_CASE("four sides split evenly by default")
{
	CHECK(GetHitSide(FacingX, FVec3(10, 2, 0)) == EHitSide::Front);
	CHECK(GetHitSide(FacingX, FVec3(-10, 1, 0)) == EHitSide::Back);
	CHECK(GetHitSide(FacingX, FVec3(1, 10, 0)) == EHitSide::Right);
	CHECK(GetHitSide(FacingX, FVec3(1, -10, 0)) == EHitSide::Left);
}

TEST_CASE("height is ignored")
{
	CHECK(GetHitSide(FacingX, FVec3(1, 0, 500)) == EHitSide::Front);
	CHECK(GetHitSide(FVec3(1, 0, -0.9), FVec3(0, 3, 40)) == EHitSide::Right);
}

TEST_CASE("a wider front arc swallows the diagonals")
{
	const FVec3 FrontRightDiagonal(1, 1.2, 0);
	CHECK(GetHitSide(FacingX, FrontRightDiagonal, 90.0) == EHitSide::Right);
	CHECK(GetHitSide(FacingX, FrontRightDiagonal, 120.0) == EHitSide::Front);
}

TEST_CASE("works for any facing, not just +X")
{
	const FVec3 FacingY(0, 1, 0);
	CHECK(GetHitSide(FacingY, FVec3(0, 5, 0)) == EHitSide::Front);
	CHECK(GetHitSide(FacingY, FVec3(-5, 0, 0)) == EHitSide::Right);
	CHECK(GetHitSide(FacingY, FVec3(5, 0, 0)) == EHitSide::Left);
}

TEST_CASE("degenerate input counts as a front hit")
{
	CHECK(GetHitSide(FacingX, FVec3(0, 0, 0)) == EHitSide::Front);
	CHECK(GetHitSide(FVec3(0, 0, 1), FVec3(1, 0, 0)) == EHitSide::Front);
}
