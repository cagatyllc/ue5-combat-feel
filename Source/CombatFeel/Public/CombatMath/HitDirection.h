// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Which side of a character a hit came from, for picking a reaction.

#pragma once

#include "CombatFeelMath.h"

namespace CombatFeelMath
{
	enum class EHitSide : uint8_t
	{
		Front,
		Back,
		Left,
		Right
	};

	/**
	 * Angle of the attacker around the victim, seen from above, relative to
	 * where the victim faces. 0 is straight ahead, positive is to the victim's
	 * right, and 180 is directly behind. Height is ignored.
	 */
	inline double GetHitAngle(const FVec3& VictimForward, const FVec3& ToAttacker)
	{
		const FVec3 Facing = VictimForward.GetSafeNormal2D();
		const FVec3 Towards = ToAttacker.GetSafeNormal2D();
		if (Facing.SizeSquared() < SmallNumber || Towards.SizeSquared() < SmallNumber)
		{
			return 0.0;
		}
		return DeltaAngle(YawOf(Facing), YawOf(Towards));
	}

	/**
	 * Sorts a hit into one of four sides. FrontArc is the full width of the
	 * front side in degrees, and the back side gets the same width. The default
	 * of 90 splits the circle into even quarters; widen it if side reactions
	 * show up too often.
	 */
	inline EHitSide GetHitSide(const FVec3& VictimForward, const FVec3& ToAttacker, double FrontArc = 90.0)
	{
		const double Angle = GetHitAngle(VictimForward, ToAttacker);
		const double HalfArc = Clamp(FrontArc, 0.0, 180.0) * 0.5;

		if (std::fabs(Angle) <= HalfArc)
		{
			return EHitSide::Front;
		}
		if (std::fabs(Angle) >= 180.0 - HalfArc)
		{
			return EHitSide::Back;
		}
		return Angle > 0.0 ? EHitSide::Right : EHitSide::Left;
	}
}
