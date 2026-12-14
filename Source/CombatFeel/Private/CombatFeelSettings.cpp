// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "CombatFeelSettings.h"

#include "CombatCameraModifier.h"

TSubclassOf<UCombatCameraModifier> UCombatFeelSettings::GetCameraModifierClass() const
{
	if (UClass* Loaded = CameraModifierClass.LoadSynchronous())
	{
		return Loaded;
	}
	return UCombatCameraModifier::StaticClass();
}
