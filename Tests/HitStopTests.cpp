// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "HitStop.h"
#include "TestHarness.h"

using namespace CombatFeelMath;

namespace
{
	FHitStopRequest Request(float Duration, float Dilation, float BlendOut)
	{
		FHitStopRequest Result;
		Result.Duration = Duration;
		Result.TimeDilation = Dilation;
		Result.BlendOut = BlendOut;
		return Result;
	}
}

TEST_CASE("idle state runs at full speed")
{
	FHitStopState State;
	CHECK(!State.IsActive());
	CHECK_NEAR(TickHitStop(State, 0.016f), 1.0, 1e-9);
}

TEST_CASE("hit stop holds, then eases back to full speed")
{
	FHitStopState State;
	AddHitStop(State, Request(0.1f, 0.01f, 0.05f));
	CHECK_NEAR(GetHitStopDilation(State), 0.01, 1e-6);

	CHECK_NEAR(TickHitStop(State, 0.05f), 0.01, 1e-6);
	CHECK_NEAR(TickHitStop(State, 0.049f), 0.01, 1e-6);

	const float Halfway = TickHitStop(State, 0.026f);
	CHECK(Halfway > 0.4f && Halfway < 0.6f);

	CHECK_NEAR(TickHitStop(State, 0.03f), 1.0, 1e-6);
	CHECK(!State.IsActive());
}

TEST_CASE("blend out never makes the actor faster than normal or slower than the hold")
{
	FHitStopState State;
	AddHitStop(State, Request(0.05f, 0.02f, 0.2f));
	float Previous = GetHitStopDilation(State);
	for (int Step = 0; Step < 40; ++Step)
	{
		const float Now = TickHitStop(State, 0.01f);
		CHECK(Now >= Previous - 1e-6f);
		CHECK(Now >= 0.02f - 1e-6f && Now <= 1.f);
		Previous = Now;
	}
}

TEST_CASE("a long hitch ends the stop instead of freezing forever")
{
	FHitStopState State;
	AddHitStop(State, Request(0.1f, 0.01f, 0.05f));
	CHECK_NEAR(TickHitStop(State, 2.0f), 1.0, 1e-9);
}

TEST_CASE("repeated hits extend the hold but do not add up")
{
	FHitStopState State;
	AddHitStop(State, Request(0.08f, 0.01f, 0.0f));
	TickHitStop(State, 0.05f);
	AddHitStop(State, Request(0.08f, 0.01f, 0.0f));
	CHECK_NEAR(State.Duration, 0.08, 1e-6);
	CHECK_NEAR(State.Elapsed, 0.0, 1e-9);

	FHitStopState Burst;
	for (int Hit = 0; Hit < 5; ++Hit)
	{
		AddHitStop(Burst, Request(0.08f, 0.01f, 0.0f));
	}
	CHECK_NEAR(Burst.Duration, 0.08, 1e-6);
}

TEST_CASE("a weak hit cannot cut a strong freeze short")
{
	FHitStopState State;
	AddHitStop(State, Request(0.2f, 0.01f, 0.05f));
	TickHitStop(State, 0.02f);
	AddHitStop(State, Request(0.05f, 0.5f, 0.0f));
	CHECK_NEAR(State.Duration, 0.18, 1e-5);
	CHECK_NEAR(GetHitStopDilation(State), 0.01, 1e-6);
	CHECK_NEAR(State.BlendOut, 0.05, 1e-6);
}

TEST_CASE("a strong hit during blend out restarts the freeze")
{
	FHitStopState State;
	AddHitStop(State, Request(0.05f, 0.3f, 0.2f));
	TickHitStop(State, 0.15f);
	const float Easing = GetHitStopDilation(State);
	CHECK(Easing > 0.3f && Easing < 1.f);

	AddHitStop(State, Request(0.1f, 0.01f, 0.05f));
	CHECK_NEAR(GetHitStopDilation(State), 0.01, 1e-6);
	CHECK_NEAR(State.Duration, 0.1, 1e-6);
}

TEST_CASE("a weak hit during blend out does not speed the actor up")
{
	FHitStopState State;
	AddHitStop(State, Request(0.05f, 0.01f, 0.2f));
	TickHitStop(State, 0.1f);
	const float Before = GetHitStopDilation(State);
	AddHitStop(State, Request(0.05f, 0.9f, 0.0f));
	CHECK(GetHitStopDilation(State) <= Before + 1e-6f);
}

TEST_CASE("empty or full-speed requests are ignored, zero dilation is clamped")
{
	FHitStopState State;
	AddHitStop(State, Request(0.f, 0.01f, 0.f));
	CHECK(!State.IsActive());
	AddHitStop(State, Request(0.1f, 1.f, 0.05f));
	CHECK(!State.IsActive());
	AddHitStop(State, Request(-1.f, 0.01f, -1.f));
	CHECK(!State.IsActive());

	AddHitStop(State, Request(0.1f, 0.f, 0.f));
	CHECK(State.IsActive());
	CHECK_NEAR(GetHitStopDilation(State), MinHitStopDilation, 1e-9);
}

TEST_CASE("zero or negative frame time leaves the state alone")
{
	FHitStopState State;
	AddHitStop(State, Request(0.1f, 0.05f, 0.f));
	TickHitStop(State, 0.f);
	TickHitStop(State, -0.5f);
	CHECK_NEAR(State.Elapsed, 0.0, 1e-9);
}
