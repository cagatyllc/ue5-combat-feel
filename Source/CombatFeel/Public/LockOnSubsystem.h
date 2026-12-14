// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LockOnSubsystem.generated.h"

class ULockOnTargetComponent;

/**
 * Keeps track of every lock-on target in the world, so finding candidates
 * is a walk over a short list instead of a physics query.
 */
UCLASS()
class COMBATFEEL_API ULockOnSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterTarget(ULockOnTargetComponent* Target);
	void UnregisterTarget(ULockOnTargetComponent* Target);

	/** Every target that is still alive, whether or not it can be targeted right now. */
	UFUNCTION(BlueprintCallable, Category = "Lock On")
	TArray<ULockOnTargetComponent*> GetTargets() const;

private:
	TArray<TWeakObjectPtr<ULockOnTargetComponent>> Targets;
};
