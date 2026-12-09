#include "Weapons/Weapon.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Equipment/EquipmentComponent.h"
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
	OnEquipmentStateChanged(false);
}

bool AWeapon::IsEquipped() const
{
	return EquippedOwner.IsValid();
}
