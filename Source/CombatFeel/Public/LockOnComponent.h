// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "LockOnComponent.generated.h"

class AController;
class APawn;
class ULockOnTargetComponent;

UENUM(BlueprintType)
enum class ELockOnEndReason : uint8
{
	/** The player let go, or ClearLockOn was called. */
	Cancelled,
	/** The target moved past BreakDistance. */
	TooFar,
	/** The target stayed hidden for longer than LostSightGrace. */
	OutOfSight,
	/** The target was destroyed or stopped being targetable. */
	TargetGone
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLockOnTargetChanged, ULockOnTargetComponent*, NewTarget, ULockOnTargetComponent*, OldTarget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLockOnEnded, ULockOnTargetComponent*, OldTarget, ELockOnEndReason, Reason);

/**
 * Souls-like target lock-on. Add it to the player's character (or to an AI
 * pawn; it works from whatever controller owns the pawn).
 *
 * While locked, it turns the controller towards the target every frame and,
 * for characters, switches them to strafing so they keep facing it. Flick the
 * look stick to jump to the next target in that direction.
 */
UCLASS(ClassGroup = (CombatFeel), meta = (BlueprintSpawnableComponent))
class COMBATFEEL_API ULockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULockOnComponent();

	// Picking a target

	/** Targets further than this from the camera are never picked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Acquire", meta = (ClampMin = "0", Units = "cm"))
	float MaxDistance = 1800.f;

	/** Half-angle of the cone in front of the camera that can pick up a target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Acquire", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float MaxAngle = 50.f;

	/** 0 picks whatever is nearest the middle of the screen, 1 picks the closest target in the cone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Acquire", meta = (ClampMin = "0", ClampMax = "1"))
	float DistanceWeight = 0.35f;

	/** Skip targets the camera can't see. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Acquire")
	bool bRequireLineOfSight = true;

	/** Channel used for the line-of-sight trace. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Acquire")
	TEnumAsByte<ECollisionChannel> SightChannel = ECC_Visibility;

	// Keeping it

	/** The lock drops once the target is further than this from the pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Keep", meta = (ClampMin = "0", Units = "cm"))
	float BreakDistance = 2400.f;

	/** How long the target may stay behind cover before the lock drops. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Keep", meta = (ClampMin = "0", Units = "s"))
	float LostSightGrace = 1.f;

	/** When the target dies or stops being targetable, move straight on to the next one, like the souls games do. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Keep")
	bool bAutoSwitchWhenTargetGone = true;

	// Camera

	/** Turn the controller towards the target while locked. Turn off to drive the camera yourself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera")
	bool bControlRotation = true;

	/** How quickly the view catches up with the target. Higher is snappier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (ClampMin = "0"))
	float TurnSpeed = 9.f;

	/** Added to the pitch that would point straight at the target. Negative looks down on it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (Units = "deg"))
	float PitchOffset = -10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (Units = "deg"))
	float MinPitch = -40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (Units = "deg"))
	float MaxPitch = 25.f;

	/** Extra pitch when the target is very close, so the view doesn't stare at its chest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (Units = "deg"))
	float NearPitchBoost = -12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (ClampMin = "0", Units = "cm"))
	float NearDistance = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera", meta = (ClampMin = "0", Units = "cm"))
	float FarDistance = 900.f;

	/** Characters stop turning towards their movement and face the target instead. Restored when the lock ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Camera")
	bool bStrafeWhileLocked = true;

	// Switching targets

	/** How far the look stick has to be pushed to count as a flick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Switch", meta = (ClampMin = "0"))
	float SwitchInputThreshold = 0.6f;

	/** Shortest time between two switches, so one long push doesn't skip through every enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Switch", meta = (ClampMin = "0", Units = "s"))
	float SwitchCooldown = 0.25f;

	/** Only targets within this many degrees of the flick direction are considered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Switch", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float SwitchCone = 60.f;

	/** Flip this if pushing the stick up switches to targets below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On|Switch")
	bool bInvertSwitchY = false;

	/** Locks on if free, lets go if locked. Returns true when locked afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Lock On")
	bool ToggleLockOn();

	/** Locks on to the best target in view. Returns false when there is nothing to lock on to. */
	UFUNCTION(BlueprintCallable, Category = "Lock On")
	bool LockOn();

	UFUNCTION(BlueprintCallable, Category = "Lock On")
	void ClearLockOn();

	/**
	 * Jumps to the nearest target in a screen direction (X right, Y up).
	 * Returns false when not locked or when nothing lies that way.
	 */
	UFUNCTION(BlueprintCallable, Category = "Lock On")
	bool SwitchTarget(FVector2D Direction);

	/**
	 * Feed your look input through this. While locked it turns stick flicks
	 * into target switches and returns true, meaning the input was used and
	 * should not also turn the camera. While free it does nothing and returns false.
	 */
	UFUNCTION(BlueprintCallable, Category = "Lock On")
	bool HandleLookInput(FVector2D LookInput);

	UFUNCTION(BlueprintPure, Category = "Lock On")
	ULockOnTargetComponent* GetTarget() const { return CurrentTarget.Get(); }

	UFUNCTION(BlueprintPure, Category = "Lock On")
	bool IsLockedOn() const { return CurrentTarget.IsValid(); }

	/** Fires on every change, including to and from no target. */
	UPROPERTY(BlueprintAssignable, Category = "Lock On")
	FLockOnTargetChanged OnTargetChanged;

	/** Fires when a lock ends, with the reason. A switch to another target doesn't count. */
	UPROPERTY(BlueprintAssignable, Category = "Lock On")
	FLockOnEnded OnLockOnEnded;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	APawn* GetPawn() const;
	AController* GetController() const;
	bool GetCameraView(FVector& OutLocation, FRotator& OutRotation) const;
	FVector GetPawnLocation() const;

	bool IsTargetable(const ULockOnTargetComponent* Target) const;
	bool HasLineOfSight(const FVector& From, const ULockOnTargetComponent* Target) const;

	void SetTarget(ULockOnTargetComponent* NewTarget);
	void EndLock(ELockOnEndReason Reason);
	void SetStrafing(bool bEnable);

	TWeakObjectPtr<ULockOnTargetComponent> CurrentTarget;
	float SecondsOutOfSight = 0.f;
	double LastSwitchTime = -1000.0;
	bool bSwitchArmed = true;

	bool bStrafing = false;
	bool bSavedOrientRotationToMovement = false;
	bool bSavedUseControllerDesiredRotation = false;
};
