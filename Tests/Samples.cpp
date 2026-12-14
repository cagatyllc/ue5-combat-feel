// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Runs the math through a few short scenarios and prints the results as JSON.
// scripts/build-assets.mjs turns them into the charts in the README, so the
// pictures always show what the code really does.

#include "CameraShake.h"
#include "HitStop.h"
#include "TargetSelection.h"

#include <cstdio>

using namespace CombatFeelMath;

namespace
{
	void PrintLockOnScene()
	{
		const FLockOnView View = { FVec3(0, 0, 0), FVec3(1, 0, 0) };
		const FLockOnRules Rules;

		struct FEnemy
		{
			const char* Name;
			FVec3 Position;
			double Priority;
		};
		const FEnemy Enemies[] = {
			{ "Ronin", FVec3(1100, 120, 0), 0.0 },
			{ "Archer", FVec3(520, -330, 0), 0.0 },
			{ "Hound", FVec3(700, 640, 0), 0.0 },
			{ "Oni", FVec3(1550, -700, 0), 0.0 },
			{ "Bandit", FVec3(-300, 250, 0), 0.0 },
			{ "Monk", FVec3(2050, 180, 0), 0.0 },
		};
		constexpr int Count = static_cast<int>(sizeof(Enemies) / sizeof(Enemies[0]));

		FVec3 Points[Count];
		for (int Index = 0; Index < Count; ++Index)
		{
			Points[Index] = Enemies[Index].Position;
		}
		const int Best = PickBestTarget(View, Points, nullptr, Count, Rules);

		std::printf("\"lockOn\":{\"maxDistance\":%.1f,\"maxAngle\":%.1f,\"best\":%d,\"enemies\":[", Rules.MaxDistance, Rules.MaxAngle, Best);
		for (int Index = 0; Index < Count; ++Index)
		{
			const FEnemy& Enemy = Enemies[Index];
			std::printf("%s{\"name\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"score\":%.3f}", Index ? "," : "", Enemy.Name, Enemy.Position.X,
				Enemy.Position.Y, ScoreTarget(View, Enemy.Position, Rules));
		}
		std::printf("]}");
	}

	void PrintHitStop()
	{
		FHitStopRequest Light;
		Light.Duration = 0.07f;
		Light.TimeDilation = 0.01f;
		Light.BlendOut = 0.05f;

		FHitStopRequest Heavy;
		Heavy.Duration = 0.12f;
		Heavy.TimeDilation = 0.01f;
		Heavy.BlendOut = 0.08f;

		constexpr float Step = 0.002f;
		constexpr int Frames = 200;

		FHitStopState Single;
		FHitStopState Combo;
		AddHitStop(Single, Heavy);
		AddHitStop(Combo, Light);

		std::printf("\"hitStop\":{\"step\":%.3f,\"single\":[", Step);
		for (int Frame = 0; Frame < Frames; ++Frame)
		{
			std::printf("%s%.4f", Frame ? "," : "", GetHitStopDilation(Single));
			TickHitStop(Single, Step);
		}
		std::printf("],\"combo\":[");
		for (int Frame = 0; Frame < Frames; ++Frame)
		{
			// A second, lighter hit lands 90 ms after the first, during its blend out.
			if (Frame == 45)
			{
				AddHitStop(Combo, Light);
			}
			std::printf("%s%.4f", Frame ? "," : "", GetHitStopDilation(Combo));
			TickHitStop(Combo, Step);
		}
		std::printf("]}");
	}

	void PrintShake()
	{
		const FTraumaShakeSettings Settings;
		FTraumaShake Shake(7U);
		constexpr float Step = 1.f / 240.f;
		constexpr int Frames = 300;

		std::printf("\"shake\":{\"step\":%.6f,\"maxYaw\":%.2f,\"hits\":[0,0.45],\"trauma\":[", Step, Settings.MaxYaw);
		float Trauma[Frames];
		float Yaw[Frames];
		for (int Frame = 0; Frame < Frames; ++Frame)
		{
			if (Frame == 0)
			{
				Shake.AddTrauma(0.8f);
			}
			if (Frame == 108)
			{
				Shake.AddTrauma(0.45f);
			}
			Trauma[Frame] = Shake.GetTrauma();
			Yaw[Frame] = Shake.GetOffset(Settings).Yaw;
			Shake.Tick(Step, Settings);
		}
		for (int Frame = 0; Frame < Frames; ++Frame)
		{
			std::printf("%s%.4f", Frame ? "," : "", Trauma[Frame]);
		}
		std::printf("],\"yaw\":[");
		for (int Frame = 0; Frame < Frames; ++Frame)
		{
			std::printf("%s%.4f", Frame ? "," : "", Yaw[Frame]);
		}
		std::printf("]}");
	}

	void PrintKick()
	{
		constexpr float Step = 1.f / 240.f;
		constexpr int Frames = 180;
		const float Ratios[] = { 0.45f, 0.65f, 1.f };

		std::printf("\"kick\":{\"step\":%.6f,\"series\":[", Step);
		for (int Series = 0; Series < 3; ++Series)
		{
			FKickSettings Settings;
			Settings.DampingRatio = Ratios[Series];
			FSpringKick Kick;
			Kick.AddImpulse(60.f);
			std::printf("%s{\"damping\":%.2f,\"values\":[", Series ? "," : "", Ratios[Series]);
			for (int Frame = 0; Frame < Frames; ++Frame)
			{
				std::printf("%s%.4f", Frame ? "," : "", Kick.GetValue());
				Kick.Tick(Step, Settings);
			}
			std::printf("]}");
		}
		std::printf("]}");
	}
}

int main()
{
	std::printf("{");
	PrintLockOnScene();
	std::printf(",");
	PrintHitStop();
	std::printf(",");
	PrintShake();
	std::printf(",");
	PrintKick();
	std::printf("}\n");
	return 0;
}
