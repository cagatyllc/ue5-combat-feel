// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// Glue between Unreal types and the engine-free math in CombatMath/.

#pragma once

#include "CoreMinimal.h"
#include "CombatMath/CombatFeelMath.h"

namespace CombatFeel
{
	inline CombatFeelMath::FVec3 ToMath(const FVector& Vector)
	{
		return CombatFeelMath::FVec3(Vector.X, Vector.Y, Vector.Z);
	}
}
