#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "AmmoComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAmmoChanged, FGameplayTag, AmmoType,
	int32, PreviousAmount, int32, NewAmount);

/** Stores runtime ammunition reserves by exact Gameplay Tag. */
UCLASS(ClassGroup = (Ammunition), meta = (BlueprintSpawnableComponent))
class SGSINTERACTIONTASK_API UAmmoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAmmoComponent();

	/** Returns whether the tag is a valid strict descendant of Ammo. */
	static bool IsAmmoType(const FGameplayTag& AmmoType);

	UFUNCTION(BlueprintPure, Category = "Ammunition")
	int32 GetAmmo(FGameplayTag AmmoType) const;

	/** Returns the amount added, limited by the integer capacity of the reserve. */
	UFUNCTION(BlueprintCallable, Category = "Ammunition")
	int32 AddAmmo(FGameplayTag AmmoType, int32 Amount);

	/** Returns the amount consumed, up to the reserve available. */
	UFUNCTION(BlueprintCallable, Category = "Ammunition")
	int32 ConsumeAmmo(FGameplayTag AmmoType, int32 Amount);

	UPROPERTY(BlueprintAssignable, Category = "Ammunition")
	FOnAmmoChanged OnAmmoChanged;

private:
	UPROPERTY(Transient)
	TMap<FGameplayTag, int32> AmmoReserves;
};
