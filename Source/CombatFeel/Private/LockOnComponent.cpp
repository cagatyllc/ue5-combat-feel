// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "LockOnComponent.h"

#include "CombatFeelConversions.h"
#include "CombatMath/LockOnCamera.h"
#include "CombatMath/TargetSelection.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "LockOnSubsystem.h"
#include "LockOnTargetComponent.h"

using CombatFeel::ToMath;

ULockOnComponent::ULockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool ULockOnComponent::ToggleLockOn()
{
	if (IsLockedOn())
	{
		ClearLockOn();
		return false;
	}
	return LockOn();
}

bool ULockOnComponent::LockOn()
{
	ULockOnSubsystem* Registry = GetWorld() ? GetWorld()->GetSubsystem<ULockOnSubsystem>() : nullptr;
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!Registry || !GetCameraView(ViewLocation, ViewRotation))
	{
		return false;
	}

	TArray<ULockOnTargetComponent*> Candidates;
	TArray<CombatFeelMath::FVec3> Points;
	TArray<double> Priorities;
	for (ULockOnTargetComponent* Target : Registry->GetTargets())
	{
		if (Target != CurrentTarget.Get() && IsTargetable(Target) && HasLineOfSight(ViewLocation, Target))
		{
			Candidates.Add(Target);
			Points.Add(ToMath(Target->GetComponentLocation()));
			Priorities.Add(Target->Priority);
		}
	}

	CombatFeelMath::FLockOnRules Rules;
	Rules.MaxDistance = MaxDistance;
	Rules.MaxAngle = MaxAngle;
	Rules.DistanceWeight = DistanceWeight;

	const CombatFeelMath::FLockOnView View = { ToMath(ViewLocation), ToMath(ViewRotation.Vector()) };
	const int32 Best = CombatFeelMath::PickBestTarget(View, Points.GetData(), Priorities.GetData(), Candidates.Num(), Rules);
	if (!Candidates.IsValidIndex(Best))
	{
		return false;
	}

	SetTarget(Candidates[Best]);
	return true;
}

void ULockOnComponent::ClearLockOn()
{
	if (IsLockedOn())
	{
		EndLock(ELockOnEndReason::Cancelled);
	}
}

bool ULockOnComponent::SwitchTarget(FVector2D Direction)
{
	ULockOnTargetComponent* Current = CurrentTarget.Get();
	ULockOnSubsystem* Registry = GetWorld() ? GetWorld()->GetSubsystem<ULockOnSubsystem>() : nullptr;
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!Current || !Registry || !GetCameraView(ViewLocation, ViewRotation))
	{
		return false;
	}

	const CombatFeelMath::FLockOnView View = { ToMath(ViewLocation), ToMath(ViewRotation.Vector()) };
	const FVector Forward = ViewRotation.Vector();

	TArray<ULockOnTargetComponent*> Candidates;
	TArray<CombatFeelMath::FViewAngles> Angles;
	for (ULockOnTargetComponent* Target : Registry->GetTargets())
	{
		if (Target == Current || !IsTargetable(Target))
		{
			continue;
		}

		// Anything in front of the camera and in range is fair game, not just the acquire cone.
		const FVector ToTarget = Target->GetComponentLocation() - ViewLocation;
		if (ToTarget.SizeSquared() > FMath::Square(MaxDistance) || FVector::DotProduct(ToTarget, Forward) <= 0.0)
		{
			continue;
		}
		if (!HasLineOfSight(ViewLocation, Target))
		{
			continue;
		}

		Candidates.Add(Target);
		Angles.Add(CombatFeelMath::GetViewAngles(View, ToMath(Target->GetComponentLocation())));
	}

	const CombatFeelMath::FViewAngles CurrentAngles = CombatFeelMath::GetViewAngles(View, ToMath(Current->GetComponentLocation()));
	const int32 Next = CombatFeelMath::PickSwitchTarget(CurrentAngles, Angles.GetData(), Candidates.Num(), Direction.X, Direction.Y, SwitchCone);
	if (!Candidates.IsValidIndex(Next))
	{
		return false;
	}

	SetTarget(Candidates[Next]);
	return true;
}

bool ULockOnComponent::HandleLookInput(FVector2D LookInput)
{
	if (!IsLockedOn())
	{
		bSwitchArmed = true;
		return false;
	}

	if (bInvertSwitchY)
	{
		LookInput.Y = -LookInput.Y;
	}

	const float Strength = static_cast<float>(LookInput.Size());
	if (bSwitchArmed && Strength >= SwitchInputThreshold)
	{
		const double Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
		if (Now - LastSwitchTime >= SwitchCooldown)
		{
			// Disarm until the stick comes back towards the middle, so holding it doesn't keep switching.
			bSwitchArmed = false;
			LastSwitchTime = Now;
			SwitchTarget(LookInput);
		}
	}
	else if (Strength < SwitchInputThreshold * 0.5f)
	{
		bSwitchArmed = true;
	}

	return true;
}

void ULockOnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearLockOn();
	Super::EndPlay(EndPlayReason);
}

void ULockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ULockOnTargetComponent* Target = CurrentTarget.Get();
	if (!IsTargetable(Target))
	{
		EndLock(ELockOnEndReason::TargetGone);
		if (bAutoSwitchWhenTargetGone)
		{
			LockOn();
		}
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (GetCameraView(ViewLocation, ViewRotation))
	{
		SecondsOutOfSight = HasLineOfSight(ViewLocation, Target) ? 0.f : SecondsOutOfSight + DeltaTime;
	}

	const FVector TargetLocation = Target->GetComponentLocation();
	const FVector PawnLocation = GetPawnLocation();

	CombatFeelMath::FLockOnBreakRules BreakRules;
	BreakRules.BreakDistance = BreakDistance;
	BreakRules.LostSightGrace = LostSightGrace;
	const double Distance = FVector::Dist(PawnLocation, TargetLocation);
	if (CombatFeelMath::ShouldBreakLock(Distance, SecondsOutOfSight, BreakRules))
	{
		EndLock(Distance > BreakDistance ? ELockOnEndReason::TooFar : ELockOnEndReason::OutOfSight);
		return;
	}

	AController* Controller = GetController();
	if (!bControlRotation || !Controller)
	{
		return;
	}

	CombatFeelMath::FLockOnCameraRules CameraRules;
	CameraRules.PitchOffset = PitchOffset;
	CameraRules.MinPitch = MinPitch;
	CameraRules.MaxPitch = MaxPitch;
	CameraRules.NearPitchBoost = NearPitchBoost;
	CameraRules.NearDistance = NearDistance;
	CameraRules.FarDistance = FarDistance;
	CameraRules.TurnSpeed = TurnSpeed;

	// Aim from the pawn's eyes rather than the camera. The camera usually
	// orbits the pawn, so aiming from it would chase its own tail.
	const APawn* Pawn = GetPawn();
	const FVector AimFrom = Pawn ? Pawn->GetPawnViewLocation() : ViewLocation;

	const FRotator Current = Controller->GetControlRotation();
	const CombatFeelMath::FLookRotation Desired = CombatFeelMath::GetDesiredLookRotation(ToMath(AimFrom), ToMath(TargetLocation), CameraRules);
	const CombatFeelMath::FLookRotation Next = CombatFeelMath::StepLookRotation({ FRotator::NormalizeAxis(Current.Pitch), Current.Yaw }, Desired, CameraRules, DeltaTime);
	Controller->SetControlRotation(FRotator(Next.Pitch, Next.Yaw, Current.Roll));
}

APawn* ULockOnComponent::GetPawn() const
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		return Pawn;
	}
	const AController* Controller = Cast<AController>(GetOwner());
	return Controller ? Controller->GetPawn() : nullptr;
}

AController* ULockOnComponent::GetController() const
{
	if (AController* Controller = Cast<AController>(GetOwner()))
	{
		return Controller;
	}
	const APawn* Pawn = GetPawn();
	return Pawn ? Pawn->GetController() : nullptr;
}

bool ULockOnComponent::GetCameraView(FVector& OutLocation, FRotator& OutRotation) const
{
	if (const AController* Controller = GetController())
	{
		// For players this is the camera; for AI it is the pawn's eyes.
		Controller->GetPlayerViewPoint(OutLocation, OutRotation);
		return true;
	}
	if (const AActor* Owner = GetOwner())
	{
		Owner->GetActorEyesViewPoint(OutLocation, OutRotation);
		return true;
	}
	return false;
}

FVector ULockOnComponent::GetPawnLocation() const
{
	if (const APawn* Pawn = GetPawn())
	{
		return Pawn->GetActorLocation();
	}
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

bool ULockOnComponent::IsTargetable(const ULockOnTargetComponent* Target) const
{
	if (!IsValid(Target) || !Target->bCanBeTargeted || !Target->IsRegistered())
	{
		return false;
	}

	// Never lock on to ourselves.
	const AActor* TargetOwner = Target->GetOwner();
	return TargetOwner && TargetOwner != GetOwner() && TargetOwner != GetPawn() && !TargetOwner->IsHidden();
}

bool ULockOnComponent::HasLineOfSight(const FVector& From, const ULockOnTargetComponent* Target) const
{
	if (!bRequireLineOfSight || !Target)
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LockOnSight), false);
	for (const AActor* Ignored : { GetOwner(), static_cast<const AActor*>(GetPawn()), Target->GetOwner() })
	{
		if (Ignored)
		{
			Params.AddIgnoredActor(Ignored);
		}
	}

	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, From, Target->GetComponentLocation(), SightChannel, Params);
}

void ULockOnComponent::SetTarget(ULockOnTargetComponent* NewTarget)
{
	ULockOnTargetComponent* OldTarget = CurrentTarget.Get();
	if (NewTarget == OldTarget)
	{
		return;
	}

	if (OldTarget)
	{
		OldTarget->NotifyLockReleased(GetOwner());
	}

	CurrentTarget = NewTarget;
	SecondsOutOfSight = 0.f;

	if (NewTarget)
	{
		NewTarget->NotifyLockedOn(GetOwner());
	}

	SetStrafing(NewTarget != nullptr);
	SetComponentTickEnabled(NewTarget != nullptr);
	OnTargetChanged.Broadcast(NewTarget, OldTarget);
}

void ULockOnComponent::EndLock(ELockOnEndReason Reason)
{
	// The weak pointer may already be stale when the target was destroyed.
	ULockOnTargetComponent* OldTarget = CurrentTarget.Get();
	if (OldTarget)
	{
		OldTarget->NotifyLockReleased(GetOwner());
	}

	CurrentTarget.Reset();
	SecondsOutOfSight = 0.f;
	SetStrafing(false);
	SetComponentTickEnabled(false);

	OnTargetChanged.Broadcast(nullptr, OldTarget);
	OnLockOnEnded.Broadcast(OldTarget, Reason);
}

void ULockOnComponent::SetStrafing(bool bEnable)
{
	ACharacter* Character = Cast<ACharacter>(GetPawn());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || bEnable == bStrafing || (bEnable && !bStrafeWhileLocked))
	{
		return;
	}

	if (bEnable)
	{
		bSavedOrientRotationToMovement = Movement->bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
	}
	else
	{
		Movement->bOrientRotationToMovement = bSavedOrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
	bStrafing = bEnable;
}
