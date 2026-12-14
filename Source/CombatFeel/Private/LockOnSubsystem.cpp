// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "LockOnSubsystem.h"

#include "LockOnTargetComponent.h"

void ULockOnSubsystem::RegisterTarget(ULockOnTargetComponent* Target)
{
	if (Target)
	{
		Targets.AddUnique(Target);
	}
}

void ULockOnSubsystem::UnregisterTarget(ULockOnTargetComponent* Target)
{
	Targets.RemoveAllSwap([Target](const TWeakObjectPtr<ULockOnTargetComponent>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Target;
	});
}

TArray<ULockOnTargetComponent*> ULockOnSubsystem::GetTargets() const
{
	TArray<ULockOnTargetComponent*> Result;
	Result.Reserve(Targets.Num());
	for (const TWeakObjectPtr<ULockOnTargetComponent>& Entry : Targets)
	{
		if (ULockOnTargetComponent* Target = Entry.Get())
		{
			Result.Add(Target);
		}
	}
	return Result;
}
