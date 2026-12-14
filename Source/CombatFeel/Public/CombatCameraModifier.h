// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "CombatMath/CameraShake.h"
#include "CombatCameraModifier.generated.h"

/**
 * Trauma-based camera shake plus a springy directional kick, layered on top
 * of whatever camera the game already has. It only offsets the final view,
 * never the control rotation, so aiming and lock-on are left alone.
 *
 * You normally don't add this yourself: UCombatFeelLibrary adds it to a
 * player the first time it is needed. Subclass it in Blueprint to tune it.
 */
UCLASS(Blueprintable, BlueprintType)
class COMBATFEEL_API UCombatCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	// Shake

	/** Largest pitch offset, reached at full trauma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "0", Units = "deg"))
	float MaxPitch = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "0", Units = "deg"))
	float MaxYaw = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "0", Units = "deg"))
	float MaxRoll = 2.f;

	/** How fast the shake moves. 15 to 25 reads as an impact, lower feels like an earthquake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "0", Units = "Hz"))
	float Frequency = 20.f;

	/** Trauma lost per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "0"))
	float TraumaDecay = 1.5f;

	/** Shake = trauma ^ exponent. 2 keeps small hits subtle, 3 even more so. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake", meta = (ClampMin = "1"))
	float TraumaExponent = 2.f;

	// Kick

	/** How hard the kick springs back. Higher settles faster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick", meta = (ClampMin = "1"))
	float KickStiffness = 300.f;

	/** 1 settles without overshooting, lower bounces back past centre once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick", meta = (ClampMin = "0", ClampMax = "2"))
	float KickDamping = 0.65f;

	// Accessibility

	/** Scales everything this modifier does. Wire it to a "camera shake" slider in your options menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility", meta = (ClampMin = "0", ClampMax = "2"))
	float IntensityScale = 1.f;

	/** Adds trauma between 0 and 1. A light hit is around 0.2, a heavy one 0.5, a boss slam 0.8. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Camera")
	void AddTrauma(float Amount);

	/** Nudges the view by roughly this many degrees and lets it spring back. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Camera")
	void AddKick(float PitchDegrees, float YawDegrees);

	/**
	 * Kicks the view along a direction in the world, for example from the
	 * attacker towards the player. Sideways hits turn the view, hits from
	 * the front tip it up.
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Camera")
	void AddDirectionalKick(FVector WorldDirection, float Degrees);

	UFUNCTION(BlueprintPure, Category = "Combat Feel|Camera")
	float GetTrauma() const { return Shake.GetTrauma(); }

	virtual bool ModifyCamera(float DeltaTime, struct FMinimalViewInfo& InOutPOV) override;

private:
	CombatFeelMath::FTraumaShakeSettings MakeShakeSettings() const;
	CombatFeelMath::FKickSettings MakeKickSettings() const;

	CombatFeelMath::FTraumaShake Shake;
	CombatFeelMath::FSpringKick PitchKick;
	CombatFeelMath::FSpringKick YawKick;
	FRotator LastViewRotation = FRotator::ZeroRotator;
};
