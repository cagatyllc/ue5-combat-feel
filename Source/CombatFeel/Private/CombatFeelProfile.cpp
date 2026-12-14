// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "CombatFeelProfile.h"

#include "Animation/AnimMontage.h"

UCombatFeelProfile::UCombatFeelProfile()
{
	VictimHitStop.Duration = 0.1f;
	VictimHitStop.BlendOut = 0.05f;
}

UAnimMontage* FDirectionalMontages::Get(ECombatHitSide Side) const
{
	UAnimMontage* Montage = nullptr;
	switch (Side)
	{
	case ECombatHitSide::Back:
		Montage = Back.Get();
		break;
	case ECombatHitSide::Left:
		Montage = Left.Get();
		break;
	case ECombatHitSide::Right:
		Montage = Right.Get();
		break;
	default:
		break;
	}
	return Montage ? Montage : Front.Get();
}
