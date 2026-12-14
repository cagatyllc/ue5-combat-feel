// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "LockOnTargetComponent.h"

#include "Engine/World.h"
#include "LockOnSubsystem.h"

ULockOnTargetComponent::ULockOnTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULockOnTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ULockOnSubsystem* Registry = GetWorld() ? GetWorld()->GetSubsystem<ULockOnSubsystem>() : nullptr)
	{
		Registry->RegisterTarget(this);
	}
}

void ULockOnTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULockOnSubsystem* Registry = GetWorld() ? GetWorld()->GetSubsystem<ULockOnSubsystem>() : nullptr)
	{
		Registry->UnregisterTarget(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ULockOnTargetComponent::NotifyLockedOn(AActor* LockedOnBy)
{
	++LockCount;
	OnLockedOn.Broadcast(LockedOnBy);
}

void ULockOnTargetComponent::NotifyLockReleased(AActor* LockedOnBy)
{
	LockCount = FMath::Max(LockCount - 1, 0);
	OnLockReleased.Broadcast(LockedOnBy);
}
