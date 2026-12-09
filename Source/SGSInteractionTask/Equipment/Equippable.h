#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Equippable.generated.h"

class AActor;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UEquippable : public UInterface
{
	GENERATED_BODY()
};

class SGSINTERACTIONTASK_API IEquippable
{
	GENERATED_BODY()

public:
	/** Checks whether this item accepts the prospective owner. Implement as a side-effect-free query. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Equipment")
	bool CanEquip(const AActor* EquipmentOwner) const;

	/**
	 * OnEquipped and OnUnequipped may update the item's presentation and interaction state.
	 * They must not independently destroy or reparent participating actors during an equipment transition.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Equipment")
	void OnEquipped(AActor* EquipmentOwner);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Equipment")
	void OnUnequipped(AActor* PreviousEquipmentOwner);

	virtual bool CanEquip_Implementation(const AActor* EquipmentOwner) const
	{
		return false;
	}

	virtual void OnEquipped_Implementation(AActor* EquipmentOwner)
	{
	}

	virtual void OnUnequipped_Implementation(AActor* PreviousEquipmentOwner)
	{
	}
};
