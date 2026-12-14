// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "HitStopSubsystem.h"

#include "CombatFeelSettings.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"

void UHitStopSubsystem::ApplyHitStop(AActor* Actor, const FHitStopSettings& Settings)
{
	const UCombatFeelSettings* ProjectSettings = GetDefault<UCombatFeelSettings>();
	if (!IsValid(Actor) || !ProjectSettings->bEnableHitStop)
	{
		return;
	}

	CombatFeelMath::FHitStopRequest Request;
	Request.Duration = FMath::Min(Settings.Duration, ProjectSettings->MaxHitStopDuration);
	Request.TimeDilation = Settings.TimeDilation;
	Request.BlendOut = Settings.BlendOut;

	FActiveStop* Stop = ActiveStops.Find(Actor);
	if (!Stop)
	{
		Stop = &ActiveStops.Add(Actor);
		Stop->OriginalDilation = Actor->CustomTimeDilation;
	}

	CombatFeelMath::AddHitStop(Stop->State, Request);
	if (!Stop->State.IsActive())
	{
		ActiveStops.Remove(Actor);
		return;
	}

	// Apply straight away rather than waiting for the next tick, so the frame
	// the hit lands on is already frozen.
	Actor->CustomTimeDilation = Stop->OriginalDilation * CombatFeelMath::GetHitStopDilation(Stop->State);
}

void UHitStopSubsystem::CancelHitStop(AActor* Actor)
{
	FActiveStop Stop;
	if (ActiveStops.RemoveAndCopyValue(Actor, Stop) && IsValid(Actor))
	{
		Actor->CustomTimeDilation = Stop.OriginalDilation;
	}
}

bool UHitStopSubsystem::IsInHitStop(AActor* Actor) const
{
	return ActiveStops.Contains(Actor);
}

void UHitStopSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ActiveStops.Num() == 0)
	{
		return;
	}

	// DeltaTime here is already scaled by the world's time dilation. The
	// stop should last the same on screen regardless, so use the raw frame time.
	const float RealDeltaTime = static_cast<float>(FApp::GetDeltaTime());

	for (auto It = ActiveStops.CreateIterator(); It; ++It)
	{
		AActor* Actor = It.Key().Get();
		if (!IsValid(Actor))
		{
			It.RemoveCurrent();
			continue;
		}

		FActiveStop& Stop = It.Value();
		const float Dilation = CombatFeelMath::TickHitStop(Stop.State, RealDeltaTime);
		if (Stop.State.IsActive())
		{
			Actor->CustomTimeDilation = Stop.OriginalDilation * Dilation;
		}
		else
		{
			Actor->CustomTimeDilation = Stop.OriginalDilation;
			It.RemoveCurrent();
		}
	}
}

TStatId UHitStopSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHitStopSubsystem, STATGROUP_Tickables);
}

void UHitStopSubsystem::Deinitialize()
{
	for (const TPair<TWeakObjectPtr<AActor>, FActiveStop>& Pair : ActiveStops)
	{
		if (AActor* Actor = Pair.Key.Get())
		{
			Actor->CustomTimeDilation = Pair.Value.OriginalDilation;
		}
	}
	ActiveStops.Empty();

	Super::Deinitialize();
}
