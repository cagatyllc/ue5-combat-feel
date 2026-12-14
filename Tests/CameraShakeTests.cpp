// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "CameraShake.h"
#include "TestHarness.h"

using namespace CombatFeelMath;

TEST_CASE("noise stays in range and is zero on whole numbers")
{
	for (uint32_t Seed = 0; Seed < 4; ++Seed)
	{
		for (int Step = -400; Step <= 400; ++Step)
		{
			const float Value = GradientNoise(Step * 0.0371, Seed);
			CHECK(Value >= -1.f && Value <= 1.f);
		}
		CHECK_NEAR(GradientNoise(3.0, Seed), 0.0, 1e-6);
		CHECK_NEAR(GradientNoise(-7.0, Seed), 0.0, 1e-6);
	}
}

TEST_CASE("noise is repeatable, smooth, and different per seed")
{
	CHECK(GradientNoise(1.37, 5U) == GradientNoise(1.37, 5U));

	float Largest = 0.f;
	for (int Step = 0; Step < 1000; ++Step)
	{
		const double X = Step * 0.01;
		const float Jump = std::fabs(GradientNoise(X + 0.001, 9U) - GradientNoise(X, 9U));
		Largest = Jump > Largest ? Jump : Largest;
	}
	CHECK(Largest < 0.01f);

	int Differences = 0;
	for (int Step = 0; Step < 50; ++Step)
	{
		Differences += GradientNoise(Step + 0.5, 1U) != GradientNoise(Step + 0.5, 2U) ? 1 : 0;
	}
	CHECK(Differences > 40);
}

TEST_CASE("noise actually moves")
{
	float Peak = 0.f;
	for (int Step = 0; Step < 200; ++Step)
	{
		const float Value = std::fabs(GradientNoise(Step * 0.25 + 0.1, 3U));
		Peak = Value > Peak ? Value : Peak;
	}
	CHECK(Peak > 0.4f);
}

TEST_CASE("trauma is clamped and decays to zero")
{
	FTraumaShakeSettings Settings;
	Settings.Decay = 2.f;
	FTraumaShake Shake;
	Shake.AddTrauma(0.7f);
	Shake.AddTrauma(0.7f);
	CHECK_NEAR(Shake.GetTrauma(), 1.0, 1e-9);

	Shake.Tick(0.25f, Settings);
	CHECK_NEAR(Shake.GetTrauma(), 0.5, 1e-6);
	Shake.Tick(1.f, Settings);
	CHECK_NEAR(Shake.GetTrauma(), 0.0, 1e-9);

	Shake.AddTrauma(-3.f);
	CHECK_NEAR(Shake.GetTrauma(), 0.0, 1e-9);
}

TEST_CASE("shake is trauma squared, so light hits stay light")
{
	const FTraumaShakeSettings Settings;
	FTraumaShake Shake;
	Shake.AddTrauma(0.5f);
	CHECK_NEAR(Shake.GetShake(Settings), 0.25, 1e-6);

	FTraumaShakeSettings Cubic;
	Cubic.Exponent = 3.f;
	CHECK_NEAR(Shake.GetShake(Cubic), 0.125, 1e-6);
}

TEST_CASE("offsets never go past the configured maximums")
{
	FTraumaShakeSettings Settings;
	Settings.Decay = 0.f;
	FTraumaShake Shake(42U);
	Shake.AddTrauma(1.f);
	for (int Frame = 0; Frame < 600; ++Frame)
	{
		Shake.Tick(1.f / 60.f, Settings);
		const FShakeOffset Offset = Shake.GetOffset(Settings);
		CHECK(std::fabs(Offset.Pitch) <= Settings.MaxPitch);
		CHECK(std::fabs(Offset.Yaw) <= Settings.MaxYaw);
		CHECK(std::fabs(Offset.Roll) <= Settings.MaxRoll);
	}
}

TEST_CASE("no trauma means no offset")
{
	const FTraumaShakeSettings Settings;
	FTraumaShake Shake;
	Shake.Tick(0.37f, Settings);
	const FShakeOffset Offset = Shake.GetOffset(Settings);
	CHECK(Offset.Pitch == 0.f && Offset.Yaw == 0.f && Offset.Roll == 0.f);
}

TEST_CASE("kick moves in the direction of the impulse and comes back")
{
	const FKickSettings Settings;
	FSpringKick Kick;
	Kick.AddImpulse(60.f);
	Kick.Tick(1.f / 60.f, Settings);
	CHECK(Kick.GetValue() > 0.f);

	float Peak = 0.f;
	for (int Frame = 0; Frame < 180; ++Frame)
	{
		Kick.Tick(1.f / 60.f, Settings);
		Peak = Kick.GetValue() > Peak ? Kick.GetValue() : Peak;
	}
	CHECK(Peak > 1.f);
	CHECK(Kick.IsSettled());
}

TEST_CASE("critically damped kick does not swing past zero")
{
	FKickSettings Settings;
	Settings.DampingRatio = 1.f;
	FSpringKick Kick;
	Kick.AddImpulse(-40.f);
	for (int Frame = 0; Frame < 240; ++Frame)
	{
		Kick.Tick(1.f / 120.f, Settings);
		CHECK(Kick.GetValue() <= 1e-5f);
	}
}

TEST_CASE("a long hitch cannot make the kick blow up")
{
	const FKickSettings Settings;
	FSpringKick Kick;
	Kick.AddImpulse(80.f);
	Kick.Tick(0.5f, Settings);
	CHECK(std::fabs(Kick.GetValue()) < 10.f);

	FSpringKick Smooth;
	Smooth.AddImpulse(80.f);
	for (int Frame = 0; Frame < 120; ++Frame)
	{
		Smooth.Tick(1.f / 240.f, Settings);
	}
	CHECK_NEAR(Kick.GetValue(), Smooth.GetValue(), 1e-3);
}

TEST_CASE("kick impulse for a peak lands close to that peak")
{
	const float Ratios[] = { 0.4f, 0.65f, 1.f, 1.5f };
	for (const float Ratio : Ratios)
	{
		FKickSettings Settings;
		Settings.DampingRatio = Ratio;
		FSpringKick Kick;
		Kick.AddImpulse(KickImpulseForPeak(2.f, Settings));

		float Peak = 0.f;
		for (int Frame = 0; Frame < 240; ++Frame)
		{
			Kick.Tick(1.f / 240.f, Settings);
			Peak = Kick.GetValue() > Peak ? Kick.GetValue() : Peak;
		}
		CHECK_NEAR(Peak, 2.0, 0.1);
	}
	CHECK(KickImpulseForPeak(-1.f, FKickSettings()) < 0.f);
}
