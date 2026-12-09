#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EquipmentComponent.generated.h"

class AActor;
class USceneComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipmentChanged, AActor*, PreviousItem, AActor*, NewItem);

/**
 * Tracks one equipped actor for this component's owner during play.
 * The slot does not manage actor lifetime. Unequip an item before destroying or transferring it.
 */
UCLASS(ClassGroup = (Equipment), meta = (BlueprintSpawnableComponent))
class SGSINTERACTIONTASK_API UEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEquipmentComponent();

	/** Sets the owner's registered attachment target while the slot is empty. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool SetAttachmentTarget(USceneComponent* Target);

	UFUNCTION(BlueprintPure, Category = "Equipment")
	AActor* GetEquippedItem() const;

	UFUNCTION(BlueprintPure, Category = "Equipment")
	bool CanEquipItem(AActor* Item) const;

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryEquipItem(AActor* Item);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryUnequipItem();

	/** Broadcast after a successful change and its item notification. */
	UPROPERTY(BlueprintAssignable, Category = "Equipment")
	FOnEquipmentChanged OnEquipmentChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsValidAttachmentTarget(const USceneComponent* Target) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<USceneComponent> AttachmentTarget;

	UPROPERTY(Transient)
	TObjectPtr<AActor> EquippedItem;

	bool bEquipmentChangeInProgress = false;
};
