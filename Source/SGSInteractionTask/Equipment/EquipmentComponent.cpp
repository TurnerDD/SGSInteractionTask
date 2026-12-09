#include "Equipment/EquipmentComponent.h"

#include "Components/SceneComponent.h"
#include "Engine/EngineTypes.h"
#include "Equipment/Equippable.h"
#include "GameFramework/Actor.h"
#include "Templates/UnrealTemplate.h"

UEquipmentComponent::UEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UEquipmentComponent::SetAttachmentTarget(USceneComponent* Target)
{
	if (bEquipmentChangeInProgress || GetEquippedItem() || !IsValidAttachmentTarget(Target))
	{
		return false;
	}

	AttachmentTarget = Target;
	return true;
}

bool UEquipmentComponent::IsValidAttachmentTarget(const USceneComponent* Target) const
{
	const AActor* Owner = GetOwner();
	return IsValid(Owner) && !Owner->IsActorBeingDestroyed()
		&& IsValid(Target) && Target->IsRegistered() && Target->GetOwner() == Owner;
}

AActor* UEquipmentComponent::GetEquippedItem() const
{
	AActor* Item = EquippedItem.Get();
	return IsValid(Item) && !Item->IsActorBeingDestroyed() ? Item : nullptr;
}

bool UEquipmentComponent::CanEquipItem(AActor* Item) const
{
	const USceneComponent* Target = AttachmentTarget.Get();
	if (!HasBegunPlay() || bEquipmentChangeInProgress || GetEquippedItem()
		|| !IsValidAttachmentTarget(Target)
		|| !IsValid(Item) || Item == GetOwner() || Item->IsActorBeingDestroyed()
		|| !Item->Implements<UEquippable>())
	{
		return false;
	}

	const USceneComponent* ItemRoot = Item->GetRootComponent();
	if (!IsValid(ItemRoot) || !ItemRoot->IsRegistered() || ItemRoot->GetWorld() != Target->GetWorld()
		|| (ItemRoot->Mobility == EComponentMobility::Static && Target->Mobility != EComponentMobility::Static))
	{
		return false;
	}

	return IEquippable::Execute_CanEquip(Item, GetOwner());
}

bool UEquipmentComponent::TryEquipItem(AActor* Item)
{
	if (!CanEquipItem(Item))
	{
		return false;
	}

	// Blueprint callbacks can read the slot without starting a nested transition.
	const TGuardValue<bool> ChangeGuard(bEquipmentChangeInProgress, true);
	USceneComponent* Target = AttachmentTarget.Get();
	if (!Item->AttachToComponent(Target, FAttachmentTransformRules::SnapToTargetNotIncludingScale))
	{
		return false;
	}

	// Attaching can run overlap callbacks before returning.
	if (!HasBegunPlay() || !IsValid(Item) || Item->IsActorBeingDestroyed() || Item->GetRootComponent() == nullptr
		|| Item->GetRootComponent()->GetAttachParent() != Target)
	{
		return false;
	}

	EquippedItem = Item;
	IEquippable::Execute_OnEquipped(Item, GetOwner());

	if (GetEquippedItem() != Item)
	{
		return false;
	}

	OnEquipmentChanged.Broadcast(nullptr, Item);
	return true;
}

bool UEquipmentComponent::TryUnequipItem()
{
	AActor* Owner = GetOwner();
	AActor* PreviousItem = GetEquippedItem();
	if (!HasBegunPlay() || bEquipmentChangeInProgress || !IsValid(Owner) || Owner->IsActorBeingDestroyed()
		|| !PreviousItem)
	{
		return false;
	}

	const TGuardValue<bool> ChangeGuard(bEquipmentChangeInProgress, true);
	PreviousItem->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	EquippedItem = nullptr;
	if (IsValid(PreviousItem) && !PreviousItem->IsActorBeingDestroyed() && HasBegunPlay())
	{
		IEquippable::Execute_OnUnequipped(PreviousItem, Owner);
	}

	if (HasBegunPlay())
	{
		OnEquipmentChanged.Broadcast(PreviousItem, nullptr);
	}
	return true;
}

void UEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EquippedItem = nullptr;
	AttachmentTarget.Reset();
	Super::EndPlay(EndPlayReason);
}
