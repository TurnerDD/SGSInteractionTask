#include "Weapons/Weapon.h"

#include "Ammunition/AmmoComponent.h"
#include "Ammunition/AmmoDefinition.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Equipment/EquipmentComponent.h"
#include "Templates/UnrealTemplate.h"
#include "Weapons/WeaponDefinition.h"

AWeapon::AWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWeapon::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyWeaponDefinition();
}

void AWeapon::ApplyWeaponDefinition()
{
	WeaponMesh->SetSkeletalMeshAsset(IsValid(WeaponDefinition) ? WeaponDefinition->WeaponMesh.Get() : nullptr);
}

void AWeapon::BeginPlay()
{
	// Initialize before the base class dispatches Blueprint BeginPlay.
	if (IsValid(WeaponDefinition))
	{
		CurrentAmmo = WeaponDefinition->MagazineCapacity;
	}

	Super::BeginPlay();
}

bool AWeapon::CanInteract_Implementation(const AActor* Interactor) const
{
	if (!IsValid(WeaponDefinition) || IsEquipped() || !IsValid(Interactor) || Interactor == this
		|| Interactor->IsActorBeingDestroyed())
	{
		return false;
	}

	const UEquipmentComponent* Equipment = Interactor->FindComponentByClass<UEquipmentComponent>();
	return IsValid(Equipment) && Equipment->CanEquipItem(const_cast<AWeapon*>(this));
}

void AWeapon::Interact_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return;
	}

	if (UEquipmentComponent* Equipment = Interactor->FindComponentByClass<UEquipmentComponent>(); IsValid(Equipment))
	{
		Equipment->TryEquipItem(this);
	}
}

FText AWeapon::GetInteractionPrompt_Implementation(const AActor* Interactor) const
{
	if (!IsValid(WeaponDefinition))
	{
		return FText::GetEmpty();
	}

	return FText::Format(NSLOCTEXT("Weapon", "PickupPrompt", "Pick up {0}"), WeaponDefinition->DisplayName);
}

FInteractionPresentationData AWeapon::GetInteractionPresentation_Implementation(const AActor* Interactor) const
{
	if (!IsValid(WeaponDefinition))
	{
		return {};
	}

	FInteractionPresentationData Presentation;
	Presentation.Title = WeaponDefinition->DisplayName;
	Presentation.Subtitle = NSLOCTEXT("Weapon", "InteractionSubtitle", "Weapon");
	Presentation.Details = FText::Format(NSLOCTEXT("Weapon", "MagazineDetails", "Magazine: {0} / {1}"),
		CurrentAmmo, WeaponDefinition->MagazineCapacity);
	Presentation.ActionLabel = NSLOCTEXT("Interaction", "PickUpAction", "Pick up");
	return Presentation;
}

bool AWeapon::CanEquip_Implementation(const AActor* EquipmentOwner) const
{
	return IsValid(WeaponDefinition) && !IsEquipped() && IsValid(EquipmentOwner)
		&& EquipmentOwner != this && !EquipmentOwner->IsActorBeingDestroyed();
}

void AWeapon::OnEquipped_Implementation(AActor* EquipmentOwner)
{
	EquippedOwner = EquipmentOwner;
	OnEquipmentStateChanged(true);
}

void AWeapon::OnUnequipped_Implementation(AActor* PreviousEquipmentOwner)
{
	EquippedOwner.Reset();
	SetAiming(false);
	OnEquipmentStateChanged(false);
}

bool AWeapon::IsEquipped() const
{
	return EquippedOwner.IsValid();
}

bool AWeapon::IsAiming() const
{
	return bIsAiming;
}

bool AWeapon::CanAim() const
{
	const AActor* EquipmentOwner = EquippedOwner.Get();
	if (!IsValid(WeaponDefinition) || IsActorBeingDestroyed() || !EquipmentOwner || EquipmentOwner->IsActorBeingDestroyed())
	{
		return false;
	}

	const UEquipmentComponent* Equipment = EquipmentOwner->FindComponentByClass<UEquipmentComponent>();
	return IsValid(Equipment) && Equipment->GetEquippedItem() == this;
}

void AWeapon::SetAiming(bool bNewAiming)
{
	if (bIsAiming == bNewAiming || (bNewAiming && !CanAim()))
	{
		return;
	}

	bIsAiming = bNewAiming;
	OnAimingChanged.Broadcast(bIsAiming);
}

bool AWeapon::CanFire() const
{
	return bIsAiming && CurrentAmmo > 0 && CanAim();
}

bool AWeapon::TryFire()
{
	if (!CanFire())
	{
		return false;
	}

	SetMagazineAmmo(CurrentAmmo - 1);
	return true;
}

UAmmoComponent* AWeapon::GetReloadAmmoComponent() const
{
	if (bReloadInProgress || !CanAim() || CurrentAmmo >= WeaponDefinition->MagazineCapacity
		|| !IsValid(WeaponDefinition->AmmoDefinition))
	{
		return nullptr;
	}

	UAmmoComponent* AmmoComponent = EquippedOwner->FindComponentByClass<UAmmoComponent>();
	return IsValid(AmmoComponent) ? AmmoComponent : nullptr;
}

bool AWeapon::CanReload() const
{
	const UAmmoComponent* AmmoComponent = GetReloadAmmoComponent();
	return AmmoComponent && AmmoComponent->GetAmmo(WeaponDefinition->AmmoDefinition->AmmoType) > 0;
}

bool AWeapon::TryReload()
{
	UAmmoComponent* AmmoComponent = GetReloadAmmoComponent();
	if (!AmmoComponent)
	{
		return false;
	}

	const int32 MissingAmmo = WeaponDefinition->MagazineCapacity - CurrentAmmo;
	int32 ConsumedAmmo;
	{
		// ConsumeAmmo broadcasts reserve changes before returning the amount transferred.
		const TGuardValue<bool> ReloadGuard(bReloadInProgress, true);
		ConsumedAmmo = AmmoComponent->ConsumeAmmo(WeaponDefinition->AmmoDefinition->AmmoType, MissingAmmo);
	}
	if (ConsumedAmmo == 0)
	{
		return false;
	}

	SetMagazineAmmo(CurrentAmmo + ConsumedAmmo);
	return true;
}

void AWeapon::SetMagazineAmmo(int32 NewAmmo)
{
	const int32 PreviousAmmo = CurrentAmmo;
	if (PreviousAmmo != NewAmmo)
	{
		CurrentAmmo = NewAmmo;
		OnMagazineChanged.Broadcast(PreviousAmmo, CurrentAmmo);
	}
}
