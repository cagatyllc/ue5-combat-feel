// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Choosing what to lock on to, and where to go when the player flicks the
// stick while already locked.

#pragma once

#include "CombatFeelMath.h"

namespace CombatFeelMath
{
	/** Where the player is looking from and in which direction. */
	struct FLockOnView
	{
		FVec3 Origin;
		FVec3 Forward = { 1.0, 0.0, 0.0 };
	};

	struct FLockOnRules
	{
		/** Targets further away than this are ignored. */
		double MaxDistance = 1800.0;

		/** Half-angle of the cone in front of the camera that can pick up a target. */
		double MaxAngle = 50.0;

		/**
		 * 0 picks whatever is closest to the middle of the screen, 1 picks the
		 * nearest target in the cone. Souls-likes sit near the middle-left: the
		 * enemy you are looking at wins unless another one is much closer.
		 */
		double DistanceWeight = 0.35;
	};

	/**
	 * Scores a lock-on point between 0 and 1, higher is better. Returns a
	 * negative number when the point is out of range or outside the cone.
	 * Priority is added on top, so a boss can win over the small fry next to it.
	 */
	inline double ScoreTarget(const FLockOnView& View, const FVec3& Point, const FLockOnRules& Rules, double Priority = 0.0)
	{
		const FVec3 ToPoint = Point - View.Origin;
		const double Distance = ToPoint.Size();
		if (Distance > Rules.MaxDistance || Rules.MaxDistance <= 0.0)
		{
			return -1.0;
		}

		const FVec3 Forward = View.Forward.GetSafeNormal();
		if (Distance < SmallNumber)
		{
			// Standing inside the target. Odd, but it is clearly the closest one.
			return 1.0 + Priority;
		}

		const double CosAngle = Clamp(Dot(Forward, ToPoint * (1.0 / Distance)), -1.0, 1.0);
		const double Angle = RadiansToDegrees(std::acos(CosAngle));
		if (Angle > Rules.MaxAngle)
		{
			return -1.0;
		}

		const double AngleScore = Rules.MaxAngle > 0.0 ? 1.0 - Angle / Rules.MaxAngle : 1.0;
		const double DistanceScore = 1.0 - Distance / Rules.MaxDistance;
		const double Weight = Clamp(Rules.DistanceWeight, 0.0, 1.0);
		return Lerp(AngleScore, DistanceScore, Weight) + Priority;
	}

	/**
	 * Index of the best candidate, or -1 when none of them qualifies.
	 * Priorities may be null when every candidate counts the same.
	 */
	inline int PickBestTarget(const FLockOnView& View, const FVec3* Points, const double* Priorities, int Count, const FLockOnRules& Rules)
	{
		int Best = -1;
		double BestScore = 0.0;
		for (int Index = 0; Index < Count; ++Index)
		{
			const double Score = ScoreTarget(View, Points[Index], Rules, Priorities ? Priorities[Index] : 0.0);
			if (Score >= 0.0 && (Best < 0 || Score > BestScore))
			{
				Best = Index;
				BestScore = Score;
			}
		}
		return Best;
	}

	/** Position of a point as seen from the view, in degrees: X to the right, Y up. */
	struct FViewAngles
	{
		double X = 0.0;
		double Y = 0.0;
	};

	inline FViewAngles GetViewAngles(const FLockOnView& View, const FVec3& Point)
	{
		const FVec3 ToPoint = Point - View.Origin;
		return { DeltaAngle(YawOf(View.Forward), YawOf(ToPoint)), PitchOf(ToPoint) - PitchOf(View.Forward) };
	}

	/**
	 * Picks the target to jump to when the player flicks the stick while locked on.
	 *
	 * Current is where the locked target sits on screen, Candidates are the
	 * other targets (see GetViewAngles), and Direction is the flick, with X to
	 * the right and Y up. Only targets within MaxConeAngle of the flick are
	 * considered. Among those, close ones win, and ones that sit off to the side
	 * of the flick count as further away than they are. Returns -1 when the
	 * flick points at nothing.
	 */
	inline int PickSwitchTarget(FViewAngles Current, const FViewAngles* Candidates, int Count, double DirectionX, double DirectionY, double MaxConeAngle = 60.0)
	{
		const double DirectionLength = std::sqrt(DirectionX * DirectionX + DirectionY * DirectionY);
		if (DirectionLength < SmallNumber)
		{
			return -1;
		}
		DirectionX /= DirectionLength;
		DirectionY /= DirectionLength;

		const double MinCos = std::cos(DegreesToRadians(Clamp(MaxConeAngle, 0.0, 180.0)));
		int Best = -1;
		double BestCost = 0.0;
		for (int Index = 0; Index < Count; ++Index)
		{
			const double OffsetX = Candidates[Index].X - Current.X;
			const double OffsetY = Candidates[Index].Y - Current.Y;
			const double Distance = std::sqrt(OffsetX * OffsetX + OffsetY * OffsetY);
			if (Distance < SmallNumber)
			{
				continue;
			}

			const double CosToFlick = (OffsetX * DirectionX + OffsetY * DirectionY) / Distance;
			if (CosToFlick < MinCos)
			{
				continue;
			}

			// Straight along the flick counts at its real distance. Off to the
			// side it counts as further away, up to twice as far at 90 degrees.
			const double Cost = Distance * (2.0 - CosToFlick);
			if (Best < 0 || Cost < BestCost)
			{
				Best = Index;
				BestCost = Cost;
			}
		}
		return Best;
	}

	struct FLockOnBreakRules
	{
		/** The lock drops once the target is further than this. A little more than MaxDistance feels right. */
		double BreakDistance = 2400.0;

		/** How long the target may stay hidden behind something before the lock drops, in seconds. */
		double LostSightGrace = 1.0;
	};

	inline bool ShouldBreakLock(double Distance, double SecondsOutOfSight, const FLockOnBreakRules& Rules)
	{
		return Distance > Rules.BreakDistance || SecondsOutOfSight > Rules.LostSightGrace;
	}
}
