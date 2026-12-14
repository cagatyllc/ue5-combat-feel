// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#pragma once

#include "CoreMinimal.h"
#include "CombatMath/HitStop.h"
#include "Subsystems/WorldSubsystem.h"
#include "HitStopSubsystem.generated.h"

USTRUCT(BlueprintType)
struct COMBATFEEL_API FHitStopSettings
{
	GENERATED_BODY()

	/** How long the freeze holds, in real seconds. 0.05 to 0.12 covers most hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Stop", meta = (ClampMin = "0", Units = "s"))
	float Duration = 0.08f;

	/** How slow the actor runs while frozen. 0.01 looks like a full stop without breaking anything. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Stop", meta = (ClampMin = "0.001", ClampMax = "1"))
	float TimeDilation = 0.01f;

	/** Time spent easing back to full speed. 0 snaps back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Stop", meta = (ClampMin = "0", Units = "s"))
	float BlendOut = 0.04f;
};

/**
 * Hit stop for individual actors, through their CustomTimeDilation.
 *
 * Only the actors you name slow down, so the rest of the world (other
 * enemies, particles, the camera) keeps moving, which is what makes a heavy
 * hit read as heavy instead of as a frame drop. Timing uses real time, so
 * the stop lasts as long as you asked no matter how slow the actor runs.
 */
UCLASS()
class COMBATFEEL_API UHitStopSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Freezes an actor briefly. Overlapping calls are merged rather than added up. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Hit Stop")
	void ApplyHitStop(AActor* Actor, const FHitStopSettings& Settings);

	/** Ends an actor's hit stop at once and gives it back its own time dilation. */
	UFUNCTION(BlueprintCallable, Category = "Combat Feel|Hit Stop")
	void CancelHitStop(AActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Combat Feel|Hit Stop")
	bool IsInHitStop(AActor* Actor) const;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

private:
	struct FActiveStop
	{
		CombatFeelMath::FHitStopState State;

		/** The actor's own dilation from before the stop, put back afterwards. */
		float OriginalDilation = 1.f;
	};

	TMap<TWeakObjectPtr<AActor>, FActiveStop> ActiveStops;
};
