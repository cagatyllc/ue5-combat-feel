// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Hit stop: freezing the attacker and the victim for a few frames when a hit
// lands, then letting them ease back to full speed.
//
// The state here is per actor. It is advanced with real (undilated) time,
// since the actors it slows down are the ones whose clocks are being bent.

#pragma once

#include "CombatFeelMath.h"

namespace CombatFeelMath
{
	/** Slowest speed a hit stop may use. A true zero freezes some animation state for good. */
	constexpr float MinHitStopDilation = 0.001f;

	struct FHitStopRequest
	{
		/** How long the freeze holds, in real seconds. Around 0.05 to 0.12 for most hits. */
		float Duration = 0.08f;

		/** Time dilation while holding. 0.01 reads as a full stop without breaking anything. */
		float TimeDilation = 0.01f;

		/** Time spent easing back to full speed after the hold. 0 snaps back. */
		float BlendOut = 0.04f;
	};

	struct FHitStopState
	{
		float Elapsed = 0.f;
		float Duration = 0.f;
		float BlendOut = 0.f;
		float TimeDilation = 1.f;

		bool IsActive() const { return Elapsed < Duration + BlendOut; }
	};

	/** Time dilation the actor should run at right now. */
	inline float GetHitStopDilation(const FHitStopState& State)
	{
		if (!State.IsActive())
		{
			return 1.f;
		}
		if (State.Elapsed < State.Duration)
		{
			return State.TimeDilation;
		}
		const float Alpha = SmoothStep(State.Duration, State.Duration + State.BlendOut, State.Elapsed);
		return Lerp(State.TimeDilation, 1.f, Alpha);
	}

	/**
	 * Adds a new hit on top of whatever is already running.
	 *
	 * Hits don't add up: a flurry of five quick hits should feel like five taps,
	 * not one long freeze. The hold restarts at the longer of what is left and
	 * the new request, the stronger slowdown wins, and an actor that is easing
	 * out never speeds up because of a new, weaker hit.
	 */
	inline void AddHitStop(FHitStopState& State, const FHitStopRequest& Request)
	{
		const float Duration = Request.Duration > 0.f ? Request.Duration : 0.f;
		const float BlendOut = Request.BlendOut > 0.f ? Request.BlendOut : 0.f;
		const float Dilation = Clamp(Request.TimeDilation, MinHitStopDilation, 1.f);
		if (Duration + BlendOut <= 0.f || Dilation >= 1.f)
		{
			return;
		}

		if (!State.IsActive())
		{
			State.Elapsed = 0.f;
			State.Duration = Duration;
			State.BlendOut = BlendOut;
			State.TimeDilation = Dilation;
			return;
		}

		const float HoldLeft = State.Duration > State.Elapsed ? State.Duration - State.Elapsed : 0.f;
		const float CurrentDilation = GetHitStopDilation(State);

		State.Elapsed = 0.f;
		State.Duration = HoldLeft > Duration ? HoldLeft : Duration;
		State.BlendOut = State.BlendOut > BlendOut ? State.BlendOut : BlendOut;
		State.TimeDilation = CurrentDilation < Dilation ? CurrentDilation : Dilation;
	}

	/** Moves the hit stop forward and returns the time dilation to use for this frame. */
	inline float TickHitStop(FHitStopState& State, float RealDeltaSeconds)
	{
		if (RealDeltaSeconds > 0.f && State.IsActive())
		{
			State.Elapsed += RealDeltaSeconds;
		}
		return GetHitStopDilation(State);
	}
}
