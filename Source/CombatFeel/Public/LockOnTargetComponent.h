// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LockOnTargetComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLockOnTargetEvent, AActor*, LockedOnBy);

/**
 * A point on an actor that can be locked on to.
 *
 * Attach it where the camera should look, usually a chest or neck socket. An
 * actor can carry more than one; a large boss might have one on the head and
 * one on the tail, and each works as its own target.
 */
UCLASS(ClassGroup = (CombatFeel), meta = (BlueprintSpawnableComponent))
class COMBATFEEL_API ULockOnTargetComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	ULockOnTargetComponent();

	/** Turn off while the actor is dead, hidden or otherwise not worth locking on to. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On")
	bool bCanBeTargeted = true;

	/**
	 * Added to this target's score when choosing what to lock on to. Scores
	 * run from 0 to 1, so 0.2 is a gentle nudge and 1 almost always wins.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On", meta = (ClampMin = "0.0"))
	float Priority = 0.f;

	/** True while at least one lock-on component is locked to this target. */
	UFUNCTION(BlueprintPure, Category = "Lock On")
	bool IsLockedOn() const { return LockCount > 0; }

	/** Good place to show a reticle. */
	UPROPERTY(BlueprintAssignable, Category = "Lock On")
	FLockOnTargetEvent OnLockedOn;

	/** Good place to hide the reticle again. */
	UPROPERTY(BlueprintAssignable, Category = "Lock On")
	FLockOnTargetEvent OnLockReleased;

	/** Called by ULockOnComponent; no need to call these yourself. */
	void NotifyLockedOn(AActor* LockedOnBy);
	void NotifyLockReleased(AActor* LockedOnBy);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	int32 LockCount = 0;
};
