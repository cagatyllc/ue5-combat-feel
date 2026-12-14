// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HitStopSubsystem.h"
#include "CombatFeelProfile.generated.h"

class UAnimMontage;
class UCameraShakeBase;
class UForceFeedbackEffect;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class ECombatHitSide : uint8
{
	Front,
	Back,
	Left,
	Right
};

/** One reaction per side the hit can come from. Empty slots fall back to Front. */
USTRUCT(BlueprintType)
struct COMBATFEEL_API FDirectionalMontages
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reactions")
	TObjectPtr<UAnimMontage> Front = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reactions")
	TObjectPtr<UAnimMontage> Back = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reactions")
	TObjectPtr<UAnimMontage> Left = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reactions")
	TObjectPtr<UAnimMontage> Right = nullptr;

	UAnimMontage* Get(ECombatHitSide Side) const;
};

/**
 * Everything one kind of hit should feel like, in one asset: a light slash,
 * a heavy overhead, a shield block, a boss stomp. Pass it to
 * UCombatFeelLibrary::PlayImpact when the hit lands.
 *
 * "Dealing" fields apply when a local player lands the hit, "Taking" fields
 * when a local player is the one hit. Getting hit should usually shake more.
 */
UCLASS(BlueprintType)
class COMBATFEEL_API UCombatFeelProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UCombatFeelProfile();

	// Hit stop

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop")
	bool bFreezeAttacker = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop", meta = (EditCondition = "bFreezeAttacker"))
	FHitStopSettings AttackerHitStop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop")
	bool bFreezeVictim = true;

	/** A victim that freezes slightly longer than the attacker makes the hit look like it had weight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop", meta = (EditCondition = "bFreezeVictim"))
	FHitStopSettings VictimHitStop;

	// Camera

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", ClampMax = "1"))
	float TraumaWhenDealing = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", ClampMax = "1"))
	float TraumaWhenTaking = 0.45f;

	/** Directional kick along the blow, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "deg"))
	float KickWhenDealing = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "deg"))
	float KickWhenTaking = 1.8f;

	/** Optional engine camera shake played on top, for shakes you have already built. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSubclassOf<UCameraShakeBase> ExtraCameraShake;

	// Controller rumble

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rumble")
	TObjectPtr<UForceFeedbackEffect> RumbleWhenDealing = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rumble")
	TObjectPtr<UForceFeedbackEffect> RumbleWhenTaking = nullptr;

	// Effects at the point of impact

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<USoundBase> ImpactSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> ImpactEffect = nullptr;

	// Victim reaction

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	FDirectionalMontages ReactionMontages;

	/** Width of the "front" side in degrees. Widen it if side reactions play too often. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float FrontArc = 90.f;

	/** Launch speed away from the attacker. 0 leaves the victim where it stands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0", Units = "cm/s"))
	float Knockback = 0.f;

	/** Upward launch speed added to the knockback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0", Units = "cm/s"))
	float KnockbackLift = 0.f;
};
