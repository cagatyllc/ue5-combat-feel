// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Camera shake driven by "trauma", the approach from Squirrel Eiserloh's GDC
// 2016 talk "Math for Game Programmers: Juicing Your Cameras With Math":
//
//   - hits add trauma, a number between 0 and 1 that fades over time
//   - the shake is trauma squared, so small hits stay subtle and big ones jolt
//   - offsets come from smooth noise instead of random numbers, so the camera
//     wobbles instead of teleporting around
//
// Next to it is a small spring "kick" that pushes the view in the direction
// of a hit and settles back, which sells where the blow came from.

#pragma once

#include "CombatFeelMath.h"

namespace CombatFeelMath
{
	/** Spreads the bits of a 32-bit integer. Cheap and good enough for noise. */
	inline uint32_t HashInt(uint32_t Value)
	{
		Value ^= Value >> 16;
		Value *= 0x7feb352dU;
		Value ^= Value >> 15;
		Value *= 0x846ca68bU;
		Value ^= Value >> 16;
		return Value;
	}

	/**
	 * Smooth 1D gradient noise in [-1, 1]. It is 0 on whole numbers and drifts
	 * smoothly in between, with roughly one bump per unit. Each seed gives a
	 * different, repeatable curve.
	 */
	inline float GradientNoise(double X, uint32_t Seed)
	{
		const double Floor = std::floor(X);
		const float Frac = static_cast<float>(X - Floor);
		const uint32_t Cell = static_cast<uint32_t>(static_cast<int64_t>(Floor));

		// Gradients between -1 and 1, picked by hashing the cell and the seed.
		const auto Gradient = [Seed](uint32_t Index)
		{
			const uint32_t Bits = HashInt(Index * 0x9e3779b9U ^ HashInt(Seed));
			return static_cast<float>(Bits & 0xffffU) / 32767.5f - 1.f;
		};

		const float Left = Gradient(Cell) * Frac;
		const float Right = Gradient(Cell + 1U) * (Frac - 1.f);
		const float Fade = Frac * Frac * Frac * (Frac * (Frac * 6.f - 15.f) + 10.f);

		// A 1D gradient noise peaks at 0.5, so double it to use the whole range.
		return Clamp(2.f * Lerp(Left, Right, Fade), -1.f, 1.f);
	}

	struct FShakeOffset
	{
		float Pitch = 0.f;
		float Yaw = 0.f;
		float Roll = 0.f;
	};

	struct FTraumaShakeSettings
	{
		/** Largest offsets in degrees, reached at full trauma. */
		float MaxPitch = 2.5f;
		float MaxYaw = 3.f;
		float MaxRoll = 2.f;

		/** How fast the noise moves, in bumps per second. 15 to 25 reads as an impact. */
		float Frequency = 20.f;

		/** Trauma lost per second. At 1.5 a full-strength shake is gone in about two thirds of a second. */
		float Decay = 1.5f;

		/** Shake = trauma ^ Exponent. 2 is the usual choice, 3 makes small hits even quieter. */
		float Exponent = 2.f;
	};

	class FTraumaShake
	{
	public:
		explicit FTraumaShake(uint32_t InSeed = 1U) : Seed(InSeed) {}

		void AddTrauma(float Amount)
		{
			Trauma = Clamp(Trauma + Amount, 0.f, 1.f);
		}

		void Reset()
		{
			Trauma = 0.f;
		}

		void Tick(float DeltaTime, const FTraumaShakeSettings& Settings)
		{
			if (DeltaTime <= 0.f)
			{
				return;
			}
			Time += static_cast<double>(DeltaTime);
			Trauma = Clamp(Trauma - Settings.Decay * DeltaTime, 0.f, 1.f);
		}

		float GetTrauma() const { return Trauma; }

		/** How strong the shake is right now, between 0 and 1. */
		float GetShake(const FTraumaShakeSettings& Settings) const
		{
			if (Trauma <= 0.f)
			{
				return 0.f;
			}
			return std::pow(Trauma, Settings.Exponent > 0.f ? Settings.Exponent : 1.f);
		}

		FShakeOffset GetOffset(const FTraumaShakeSettings& Settings) const
		{
			const float Shake = GetShake(Settings);
			if (Shake <= 0.f)
			{
				return {};
			}

			// Each axis reads its own noise curve, so they don't move in lockstep.
			const double Phase = Time * static_cast<double>(Settings.Frequency);
			FShakeOffset Offset;
			Offset.Pitch = Settings.MaxPitch * Shake * GradientNoise(Phase, Seed);
			Offset.Yaw = Settings.MaxYaw * Shake * GradientNoise(Phase, Seed + 1U);
			Offset.Roll = Settings.MaxRoll * Shake * GradientNoise(Phase, Seed + 2U);
			return Offset;
		}

	private:
		float Trauma = 0.f;
		double Time = 0.0;
		uint32_t Seed = 1U;
	};

	struct FKickSettings
	{
		/** How hard the spring pulls back. Higher settles faster. */
		float Stiffness = 300.f;

		/**
		 * 1 settles without swinging past the rest point. A bit lower lets the
		 * view bounce once, which reads as weight.
		 */
		float DampingRatio = 0.65f;
	};

	/**
	 * The impulse that makes a kick peak at roughly PeakOffset (in degrees for
	 * a camera). Lets callers think in "how far should the view move" instead
	 * of spring velocities.
	 */
	inline float KickImpulseForPeak(float PeakOffset, const FKickSettings& Settings)
	{
		const double Omega = std::sqrt(static_cast<double>(Settings.Stiffness > 0.f ? Settings.Stiffness : 0.f));
		if (Omega < SmallNumber)
		{
			return 0.f;
		}

		const double Zeta = Settings.DampingRatio > 0.f ? static_cast<double>(Settings.DampingRatio) : 0.0;
		double PeakPerImpulse = 0.0;
		if (std::fabs(Zeta - 1.0) < 1.e-3)
		{
			// Critical: x(t) = v t e^(-w t), which peaks at t = 1 / w.
			PeakPerImpulse = 1.0 / (Omega * std::exp(1.0));
		}
		else if (Zeta < 1.0)
		{
			// Underdamped: x(t) = v / wd * e^(-z w t) * sin(wd t), peaking where tan(wd t) = wd / (z w).
			const double Root = std::sqrt(1.0 - Zeta * Zeta);
			const double PeakTime = std::atan2(Root, Zeta) / (Omega * Root);
			PeakPerImpulse = std::exp(-Zeta * Omega * PeakTime) / Omega;
		}
		else
		{
			// Overdamped: x(t) = v / (r1 - r2) * (e^(r1 t) - e^(r2 t)) with two negative roots.
			const double Root = std::sqrt(Zeta * Zeta - 1.0);
			const double R1 = -Omega * (Zeta - Root);
			const double R2 = -Omega * (Zeta + Root);
			const double PeakTime = std::log(R2 / R1) / (R1 - R2);
			PeakPerImpulse = (std::exp(R1 * PeakTime) - std::exp(R2 * PeakTime)) / (R1 - R2);
		}
		return static_cast<float>(static_cast<double>(PeakOffset) / PeakPerImpulse);
	}

	/**
	 * A damped spring on one axis. AddImpulse gives it a shove, Tick moves it,
	 * and it always comes back to 0. Each frame is split into millisecond steps,
	 * which keeps it accurate and means a hitch can't make it explode.
	 */
	class FSpringKick
	{
	public:
		void AddImpulse(float Velocity)
		{
			CurrentVelocity += Velocity;
		}

		void Reset()
		{
			Value = 0.f;
			CurrentVelocity = 0.f;
		}

		void Tick(float DeltaTime, const FKickSettings& Settings)
		{
			if (DeltaTime <= 0.f)
			{
				return;
			}

			const float Stiffness = Settings.Stiffness > 0.f ? Settings.Stiffness : 0.f;
			const float Damping = 2.f * (Settings.DampingRatio > 0.f ? Settings.DampingRatio : 0.f) * std::sqrt(Stiffness);
			constexpr float MaxStep = 1.f / 1000.f;

			float Remaining = DeltaTime;
			while (Remaining > 0.f)
			{
				const float Step = Remaining < MaxStep ? Remaining : MaxStep;
				CurrentVelocity += (-Stiffness * Value - Damping * CurrentVelocity) * Step;
				Value += CurrentVelocity * Step;
				Remaining -= Step;
			}

			// Park it once it can no longer be seen, so the camera stops doing work.
			if (std::fabs(Value) < 1.e-4f && std::fabs(CurrentVelocity) < 1.e-3f)
			{
				Reset();
			}
		}

		float GetValue() const { return Value; }
		bool IsSettled() const { return Value == 0.f && CurrentVelocity == 0.f; }

	private:
		float Value = 0.f;
		float CurrentVelocity = 0.f;
	};
}
