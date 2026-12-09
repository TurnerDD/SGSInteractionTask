#pragma once

#include "CoreMinimal.h"
#include "Equipment/Equippable.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "Weapon.generated.h"

class UAmmoComponent;
class USkeletalMeshComponent;
class UWeaponDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAimingChanged, bool, bAiming);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMagazineChanged, int32, PreviousAmmo, int32, NewAmmo);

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

	UFUNCTION(BlueprintPure, Category = "Weapon|Aiming")
	bool IsAiming() const;

	UFUNCTION(BlueprintPure, Category = "Weapon|Aiming")
	bool CanAim() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Aiming")
	void SetAiming(bool bNewAiming);

	UFUNCTION(BlueprintPure, Category = "Weapon|Magazine")
	bool CanFire() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Magazine")
	bool TryFire();

	UFUNCTION(BlueprintPure, Category = "Weapon|Magazine")
	bool CanReload() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Magazine")
	bool TryReload();

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Aiming")
	FOnAimingChanged OnAimingChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Magazine")
	FOnMagazineChanged OnMagazineChanged;

protected:
	virtual void BeginPlay() override;

	/** Update Blueprint presentation after the native equipped state changes. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Equipment")
	void OnEquipmentStateChanged(bool bIsEquipped);

	/** Called after a successful shot consumes a round. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Firing")
	void OnFired();

private:
	UAmmoComponent* GetReloadAmmoComponent() const;
	void SetMagazineAmmo(int32 NewAmmo);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWeaponDefinition> WeaponDefinition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	int32 CurrentAmmo = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> EquippedOwner;

	bool bIsAiming = false;
	bool bReloadInProgress = false;
};
