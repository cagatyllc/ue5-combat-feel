// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CombatFeelSettings.generated.h"

class UCombatCameraModifier;

/** Project Settings > Plugins > Combat Feel. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combat Feel"))
class COMBATFEEL_API UCombatFeelSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/**
	 * Camera modifier added to players for shake and kicks. Make a Blueprint
	 * child of CombatCameraModifier to tune the shake without code, then pick it here.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Camera")
	TSoftClassPtr<UCombatCameraModifier> CameraModifierClass;

	/** Master switch, handy for an accessibility option or for debugging timing. */
	UPROPERTY(Config, EditAnywhere, Category = "Hit Stop")
	bool bEnableHitStop = true;

	/** No single hit stop may hold for longer than this, whatever a profile asks for. */
	UPROPERTY(Config, EditAnywhere, Category = "Hit Stop", meta = (ClampMin = "0", Units = "s"))
	float MaxHitStopDuration = 0.3f;

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** The class from CameraModifierClass, or the plain CombatCameraModifier when none is set. */
	TSubclassOf<UCombatCameraModifier> GetCameraModifierClass() const;
};
