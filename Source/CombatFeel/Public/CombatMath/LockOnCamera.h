// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Turning the camera towards a locked target.

#pragma once

#include "CombatFeelMath.h"

namespace CombatFeelMath
{
	struct FLookRotation
	{
		double Pitch = 0.0;
		double Yaw = 0.0;
	};

	struct FLockOnCameraRules
	{
		/**
		 * Added to the pitch that would point straight at the target. A few
		 * degrees down keeps the player's own character in the bottom of the frame.
		 */
		double PitchOffset = -10.0;

		/** Limits on the final pitch, so a tall boss doesn't point the camera at the sky. */
		double MinPitch = -40.0;
		double MaxPitch = 25.0;

		/**
		 * Close targets pull the camera down further, up to this many extra
		 * degrees when the target is at NearDistance or closer. Stops the view
		 * from staring at an enemy's chest when it is right on top of you.
		 */
		double NearPitchBoost = -12.0;
		double NearDistance = 250.0;
		double FarDistance = 900.0;

		/** How quickly the camera catches up. Higher is snappier; 0 or less snaps at once. */
		double TurnSpeed = 9.0;
	};

	/** The rotation the camera should settle at to keep a target framed. */
	inline FLookRotation GetDesiredLookRotation(const FVec3& From, const FVec3& Target, const FLockOnCameraRules& Rules)
	{
		const FVec3 ToTarget = Target - From;

		double NearFactor = 0.0;
		if (Rules.FarDistance > Rules.NearDistance)
		{
			const double Distance2D = ToTarget.Size2D();
			NearFactor = 1.0 - Clamp((Distance2D - Rules.NearDistance) / (Rules.FarDistance - Rules.NearDistance), 0.0, 1.0);
		}

		FLookRotation Result;
		Result.Yaw = YawOf(ToTarget);
		Result.Pitch = Clamp(PitchOf(ToTarget) + Rules.PitchOffset + Rules.NearPitchBoost * NearFactor, Rules.MinPitch, Rules.MaxPitch);
		return Result;
	}

	/** One frame of turning from Current towards Desired. */
	inline FLookRotation StepLookRotation(const FLookRotation& Current, const FLookRotation& Desired, const FLockOnCameraRules& Rules, double DeltaTime)
	{
		FLookRotation Result;
		Result.Yaw = InterpAngle(Current.Yaw, Desired.Yaw, Rules.TurnSpeed, DeltaTime);
		Result.Pitch = InterpAngle(Current.Pitch, Desired.Pitch, Rules.TurnSpeed, DeltaTime);
		return Result;
	}
}
