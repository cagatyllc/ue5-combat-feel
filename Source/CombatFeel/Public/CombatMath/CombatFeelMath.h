// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// The small amount of vector math the rest of CombatMath/ needs.
//
// Everything under CombatMath/ is plain C++17 with no engine includes. The plugin
// uses it through thin Unreal wrappers, and Tests/ compiles the same headers
// with a normal compiler so the behaviour can be checked without an editor.
// Units follow Unreal: centimetres, degrees, X forward, Y right, Z up.

#pragma once

#include <cmath>
#include <cstdint>

namespace CombatFeelMath
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double SmallNumber = 1.e-8;

	struct FVec3
	{
		double X = 0.0;
		double Y = 0.0;
		double Z = 0.0;

		constexpr FVec3() = default;
		constexpr FVec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}

		constexpr FVec3 operator+(const FVec3& Other) const { return { X + Other.X, Y + Other.Y, Z + Other.Z }; }
		constexpr FVec3 operator-(const FVec3& Other) const { return { X - Other.X, Y - Other.Y, Z - Other.Z }; }
		constexpr FVec3 operator*(double Scale) const { return { X * Scale, Y * Scale, Z * Scale }; }
		constexpr FVec3 operator-() const { return { -X, -Y, -Z }; }

		double SizeSquared() const { return X * X + Y * Y + Z * Z; }
		double Size() const { return std::sqrt(SizeSquared()); }
		double Size2D() const { return std::sqrt(X * X + Y * Y); }

		/** Unit vector in the same direction, or zero when the vector is too short to have one. */
		FVec3 GetSafeNormal() const
		{
			const double Length = Size();
			return Length > SmallNumber ? *this * (1.0 / Length) : FVec3();
		}

		/** Same as GetSafeNormal, but flattened onto the ground plane first. */
		FVec3 GetSafeNormal2D() const
		{
			const double Length = Size2D();
			return Length > SmallNumber ? FVec3(X / Length, Y / Length, 0.0) : FVec3();
		}
	};

	inline double Dot(const FVec3& A, const FVec3& B)
	{
		return A.X * B.X + A.Y * B.Y + A.Z * B.Z;
	}

	inline FVec3 Cross(const FVec3& A, const FVec3& B)
	{
		return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X };
	}

	template <typename T>
	constexpr T Clamp(T Value, T Min, T Max)
	{
		return Value < Min ? Min : (Value > Max ? Max : Value);
	}

	template <typename T>
	constexpr T Lerp(T A, T B, T Alpha)
	{
		return A + (B - A) * Alpha;
	}

	/** 0 at Edge0, 1 at Edge1, with a smooth start and stop in between. */
	inline float SmoothStep(float Edge0, float Edge1, float X)
	{
		if (Edge1 <= Edge0)
		{
			return X < Edge0 ? 0.f : 1.f;
		}
		const float T = Clamp((X - Edge0) / (Edge1 - Edge0), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	inline double RadiansToDegrees(double Radians) { return Radians * (180.0 / Pi); }
	inline double DegreesToRadians(double Degrees) { return Degrees * (Pi / 180.0); }

	/** Wraps an angle into (-180, 180]. */
	inline double NormalizeAngle(double Degrees)
	{
		double Result = std::fmod(Degrees, 360.0);
		if (Result <= -180.0)
		{
			Result += 360.0;
		}
		else if (Result > 180.0)
		{
			Result -= 360.0;
		}
		return Result;
	}

	/** Shortest signed turn that takes From to To, in degrees. */
	inline double DeltaAngle(double From, double To)
	{
		return NormalizeAngle(To - From);
	}

	/** Heading of a direction on the ground plane. 0 is +X, 90 is +Y (to the right). */
	inline double YawOf(const FVec3& Direction)
	{
		return RadiansToDegrees(std::atan2(Direction.Y, Direction.X));
	}

	/** Elevation of a direction above the ground plane, in degrees. */
	inline double PitchOf(const FVec3& Direction)
	{
		return RadiansToDegrees(std::atan2(Direction.Z, Direction.Size2D()));
	}

	/**
	 * How far to move towards a target this frame when chasing it at a given
	 * speed. Using an exponent instead of Speed * DeltaTime keeps the result the
	 * same at 30 and 144 frames per second, and never overshoots.
	 */
	inline double ExpSmoothingAlpha(double Speed, double DeltaTime)
	{
		if (Speed <= 0.0)
		{
			return 1.0;
		}
		return 1.0 - std::exp(-Speed * (DeltaTime > 0.0 ? DeltaTime : 0.0));
	}

	/** Moves an angle towards a target along the short way round. */
	inline double InterpAngle(double Current, double Target, double Speed, double DeltaTime)
	{
		return NormalizeAngle(Current + DeltaAngle(Current, Target) * ExpSmoothingAlpha(Speed, DeltaTime));
	}
}
