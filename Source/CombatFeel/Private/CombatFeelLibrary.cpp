// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "CombatFeelLibrary.h"

#include "Animation/AnimMontage.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "CombatCameraModifier.h"
#include "CombatFeelConversions.h"
#include "CombatFeelSettings.h"
#include "CombatMath/HitDirection.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/ForceFeedbackEffect.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

namespace
{
	APlayerController* GetLocalPlayer(AActor* Actor)
	{
		if (APlayerController* AsController = Cast<APlayerController>(Actor))
		{
			return AsController->IsLocalController() ? AsController : nullptr;
		}

		const APawn* Pawn = Cast<APawn>(Actor);
		APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
		return Controller && Controller->IsLocalController() ? Controller : nullptr;
	}

	FHitStopSettings ScaleHitStop(FHitStopSettings Settings, float Scale)
	{
		Settings.Duration *= Scale;
		return Settings;
	}

	void FeelOnCamera(APlayerController* Player, float Trauma, float Kick, const FVector& Direction, UForceFeedbackEffect* Rumble, TSubclassOf<UCameraShakeBase> ExtraShake, float Scale)
	{
		if (UCombatCameraModifier* Camera = UCombatFeelLibrary::GetCombatCamera(Player))
		{
			Camera->AddTrauma(Trauma * Scale);
			Camera->AddDirectionalKick(Direction, Kick * Scale);
		}
		if (ExtraShake && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraShake(ExtraShake, Scale);
		}
		if (Rumble)
		{
			Player->ClientPlayForceFeedback(Rumble);
		}
	}
}

ECombatHitSide UCombatFeelLibrary::PlayImpact(const UObject* WorldContextObject, const UCombatFeelProfile* Profile, AActor* Attacker, AActor* Victim, const FHitResult& Hit, float Scale)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World || !Profile || !IsValid(Victim))
	{
		return ECombatHitSide::Front;
	}
	Scale = FMath::Max(Scale, 0.f);

	const FVector VictimLocation = Victim->GetActorLocation();
	const FVector AttackerLocation = IsValid(Attacker) ? Attacker->GetActorLocation() : FVector(Hit.TraceStart);
	const bool bHasImpactPoint = Hit.bBlockingHit || !FVector(Hit.ImpactPoint).IsNearlyZero();
	const FVector ImpactPoint = bHasImpactPoint ? FVector(Hit.ImpactPoint) : VictimLocation;

	// The way the blow travels: from the attacker through the victim.
	FVector BlowDirection = (VictimLocation - AttackerLocation).GetSafeNormal();
	if (BlowDirection.IsZero())
	{
		BlowDirection = -Victim->GetActorForwardVector();
	}

	const ECombatHitSide Side = GetHitSide(Victim, AttackerLocation, Profile->FrontArc);

	if (UHitStopSubsystem* HitStop = World->GetSubsystem<UHitStopSubsystem>())
	{
		if (Profile->bFreezeAttacker && IsValid(Attacker))
		{
			HitStop->ApplyHitStop(Attacker, ScaleHitStop(Profile->AttackerHitStop, Scale));
		}
		if (Profile->bFreezeVictim)
		{
			HitStop->ApplyHitStop(Victim, ScaleHitStop(Profile->VictimHitStop, Scale));
		}
	}

	if (APlayerController* Player = GetLocalPlayer(Attacker))
	{
		FeelOnCamera(Player, Profile->TraumaWhenDealing, Profile->KickWhenDealing, BlowDirection, Profile->RumbleWhenDealing, Profile->ExtraCameraShake, Scale);
	}
	if (APlayerController* Player = GetLocalPlayer(Victim))
	{
		FeelOnCamera(Player, Profile->TraumaWhenTaking, Profile->KickWhenTaking, BlowDirection, Profile->RumbleWhenTaking, Profile->ExtraCameraShake, Scale);
	}

	if (Profile->ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Profile->ImpactSound, ImpactPoint);
	}
	if (Profile->ImpactEffect)
	{
		const FVector Normal = bHasImpactPoint && !FVector(Hit.ImpactNormal).IsNearlyZero() ? FVector(Hit.ImpactNormal) : -BlowDirection;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Profile->ImpactEffect, ImpactPoint, Normal.Rotation());
	}

	if (ACharacter* Character = Cast<ACharacter>(Victim))
	{
		if (UAnimMontage* Montage = Profile->ReactionMontages.Get(Side))
		{
			Character->PlayAnimMontage(Montage);
		}

		const float Push = Profile->Knockback * Scale;
		const float Lift = Profile->KnockbackLift * Scale;
		if (Push > 0.f || Lift > 0.f)
		{
			Character->LaunchCharacter(BlowDirection.GetSafeNormal2D() * Push + FVector(0.0, 0.0, Lift), true, Lift > 0.f);
		}
	}

	return Side;
}

void UCombatFeelLibrary::ApplyHitStop(AActor* Actor, FHitStopSettings Settings)
{
	UWorld* World = IsValid(Actor) ? Actor->GetWorld() : nullptr;
	if (UHitStopSubsystem* HitStop = World ? World->GetSubsystem<UHitStopSubsystem>() : nullptr)
	{
		HitStop->ApplyHitStop(Actor, Settings);
	}
}

UCombatCameraModifier* UCombatFeelLibrary::GetCombatCamera(APlayerController* PlayerController)
{
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
	{
		return nullptr;
	}

	const TSubclassOf<UCombatCameraModifier> ModifierClass = GetDefault<UCombatFeelSettings>()->GetCameraModifierClass();
	if (UCameraModifier* Existing = CameraManager->FindCameraModifierByClass(ModifierClass))
	{
		return Cast<UCombatCameraModifier>(Existing);
	}
	return Cast<UCombatCameraModifier>(CameraManager->AddNewCameraModifier(ModifierClass));
}

void UCombatFeelLibrary::AddCameraTrauma(APlayerController* PlayerController, float Trauma)
{
	if (UCombatCameraModifier* Camera = GetCombatCamera(PlayerController))
	{
		Camera->AddTrauma(Trauma);
	}
}

ECombatHitSide UCombatFeelLibrary::GetHitSide(const AActor* Victim, FVector AttackerLocation, float FrontArc)
{
	if (!Victim)
	{
		return ECombatHitSide::Front;
	}

	const FVector ToAttacker = AttackerLocation - Victim->GetActorLocation();
	switch (CombatFeelMath::GetHitSide(CombatFeel::ToMath(Victim->GetActorForwardVector()), CombatFeel::ToMath(ToAttacker), FrontArc))
	{
	case CombatFeelMath::EHitSide::Back:
		return ECombatHitSide::Back;
	case CombatFeelMath::EHitSide::Left:
		return ECombatHitSide::Left;
	case CombatFeelMath::EHitSide::Right:
		return ECombatHitSide::Right;
	default:
		return ECombatHitSide::Front;
	}
}
