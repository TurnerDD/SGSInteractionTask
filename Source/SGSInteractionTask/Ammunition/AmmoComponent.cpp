#include "Ammunition/AmmoComponent.h"

namespace
{
	bool IsAmmoType(const FGameplayTag& AmmoType)
	{
		static const FName AmmoRootName(TEXT("Ammo"));
		const FGameplayTag AmmoRoot = FGameplayTag::RequestGameplayTag(AmmoRootName, false);
		return AmmoType.IsValid() && AmmoType != AmmoRoot && AmmoType.MatchesTag(AmmoRoot);
	}
}

UAmmoComponent::UAmmoComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UAmmoComponent::GetAmmo(FGameplayTag AmmoType) const
{
	return AmmoReserves.FindRef(AmmoType);
}

int32 UAmmoComponent::AddAmmo(FGameplayTag AmmoType, int32 Amount)
{
	if (Amount <= 0 || !IsAmmoType(AmmoType))
	{
		return 0;
	}

	const int32 PreviousAmount = GetAmmo(AmmoType);
	const int32 AddedAmount = FMath::Min(Amount, MAX_int32 - PreviousAmount);
	if (AddedAmount == 0)
	{
		return 0;
	}

	const int32 NewAmount = PreviousAmount + AddedAmount;
	AmmoReserves.Add(AmmoType, NewAmount);
	OnAmmoChanged.Broadcast(AmmoType, PreviousAmount, NewAmount);
	return AddedAmount;
}

int32 UAmmoComponent::ConsumeAmmo(FGameplayTag AmmoType, int32 Amount)
{
	if (Amount <= 0 || !IsAmmoType(AmmoType))
	{
		return 0;
	}

	const int32 PreviousAmount = GetAmmo(AmmoType);
	const int32 ConsumedAmount = FMath::Min(Amount, PreviousAmount);
	if (ConsumedAmount == 0)
	{
		return 0;
	}

	const int32 NewAmount = PreviousAmount - ConsumedAmount;
	if (NewAmount == 0)
	{
		AmmoReserves.Remove(AmmoType);
	}
	else
	{
		AmmoReserves.Add(AmmoType, NewAmount);
	}

	OnAmmoChanged.Broadcast(AmmoType, PreviousAmount, NewAmount);
	return ConsumedAmount;
}
