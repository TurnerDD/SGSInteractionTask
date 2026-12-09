#pragma once

#include "CoreMinimal.h"
#include "Equipment/Equippable.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "Weapon.generated.h"

class USkeletalMeshComponent;
class UWeaponDefinition;

UCLASS(Blueprintable, PrioritizeCategories = (Weapon), AutoExpandCategories = (Weapon))
class SGSINTERACTIONTASK_API AWeapon : public AActor, public IInteractable, public IEquippable
{
	GENERATED_BODY()

public:
	AWeapon();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual bool CanInteract_Implementation(const AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionPrompt_Implementation(const AActor* Interactor) const override;
	virtual FInteractionPresentationData GetInteractionPresentation_Implementation(const AActor* Interactor) const override;

	virtual bool CanEquip_Implementation(const AActor* EquipmentOwner) const override;
	virtual void OnEquipped_Implementation(AActor* EquipmentOwner) override;
	virtual void OnUnequipped_Implementation(AActor* PreviousEquipmentOwner) override;

	UFUNCTION(BlueprintPure, Category = "Weapon|Equipment")
	bool IsEquipped() const;

protected:
	virtual void BeginPlay() override;

	/** Update Blueprint presentation after the native equipped state changes. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Equipment")
	void OnEquipmentStateChanged(bool bIsEquipped);

private:
	void ApplyWeaponDefinition();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWeaponDefinition> WeaponDefinition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	int32 CurrentAmmo = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> EquippedOwner;
};
