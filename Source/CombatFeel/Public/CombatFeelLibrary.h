// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "CombatFeelProfile.h"
#include "Engine/HitResult.h"
#include "HitStopSubsystem.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CombatFeelLibrary.generated.h"

class APlayerController;
class UCombatCameraModifier;

UCLASS()
class COMBATFEEL_API UCombatFeelLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Plays everything a profile describes for one landed hit: hit stop on
	 * both sides, camera shake and rumble for any local player involved,
	 * sound and effect at the impact point, and the victim's reaction.
	 *
	 * Call it where your game decides a hit happened, on every machine that
	 * should feel it. Nothing here is replicated. Scale multiplies the whole
	 * thing; use it for charged attacks or critical hits.
	 *
	 * Returns the side the hit came from, in case you want to do more with it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "Scale"))
	static ECombatHitSide PlayImpact(const UObject* WorldContextObject, const UCombatFeelProfile* Profile, AActor* Attacker, AActor* Victim, const FHitResult& Hit, float Scale = 1.f);

	/** Freezes one actor briefly. See UHitStopSubsystem. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Hit Stop")
	static void ApplyHitStop(AActor* Actor, FHitStopSettings Settings);

	/** The player's combat camera modifier, added on first use. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Camera")
	static UCombatCameraModifier* GetCombatCamera(APlayerController* PlayerController);

	/** Shakes a player's camera. 0.2 is a light hit, 0.5 heavy, 0.8 a boss slam. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Camera")
	static void AddCameraTrauma(APlayerController* PlayerController, float Trauma);

	/** Which side of the victim an attacker standing at AttackerLocation would hit. */
	UFUNCTION(BlueprintPure, Category = "Combat Feel")
	static ECombatHitSide GetHitSide(const AActor* Victim, FVector AttackerLocation, float FrontArc = 90.f);
};
