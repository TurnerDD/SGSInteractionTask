#include "Ammunition/AmmoPickup.h"

#include "Ammunition/AmmoComponent.h"
#include "Ammunition/AmmoDefinition.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Templates/UnrealTemplate.h"

AAmmoPickup::AAmmoPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	AmmoMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AmmoMesh"));
	SetRootComponent(AmmoMesh);
	AmmoMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAmmoPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	AmmoMesh->SetStaticMesh(IsValid(AmmoDefinition) ? AmmoDefinition->AmmoMesh.Get() : nullptr);
}

UAmmoComponent* AAmmoPickup::FindAmmoRecipient(const AActor* Interactor) const
{
	if (bTransferInProgress || IsActorBeingDestroyed() || !IsValid(AmmoDefinition) || AmmoAmount <= 0
		|| !IsValid(Interactor) || Interactor == this || Interactor->IsActorBeingDestroyed())
	{
		return nullptr;
	}

	static const FName AmmoRootName(TEXT("Ammo"));
	const FGameplayTag AmmoRoot = FGameplayTag::RequestGameplayTag(AmmoRootName, false);
	const FGameplayTag AmmoType = AmmoDefinition->AmmoType;
	if (!AmmoType.IsValid() || AmmoType == AmmoRoot || !AmmoType.MatchesTag(AmmoRoot))
	{
		return nullptr;
	}

	UAmmoComponent* AmmoComponent = Interactor->FindComponentByClass<UAmmoComponent>();
	return IsValid(AmmoComponent) ? AmmoComponent : nullptr;
}

bool AAmmoPickup::CanInteract_Implementation(const AActor* Interactor) const
{
	return FindAmmoRecipient(Interactor) != nullptr;
}

void AAmmoPickup::Interact_Implementation(AActor* Interactor)
{
	UAmmoComponent* AmmoComponent = FindAmmoRecipient(Interactor);
	if (!AmmoComponent)
	{
		return;
	}

	// AddAmmo broadcasts synchronously, before the pickup can subtract the transferred amount.
	const TGuardValue<bool> TransferGuard(bTransferInProgress, true);
	const int32 AddedAmount = AmmoComponent->AddAmmo(AmmoDefinition->AmmoType, AmmoAmount);
	if (AddedAmount == 0)
	{
		return;
	}

	AmmoAmount -= AddedAmount;
	if (AmmoAmount == 0)
	{
		Destroy();
	}
}

FText AAmmoPickup::GetInteractionPrompt_Implementation(const AActor* Interactor) const
{
	if (!IsValid(AmmoDefinition) || AmmoAmount <= 0)
	{
		return FText::GetEmpty();
	}

	return FText::Format(NSLOCTEXT("AmmoPickup", "PickupPrompt", "Pick up {0} ({1})"),
		AmmoDefinition->DisplayName, FText::AsNumber(AmmoAmount));
}

FInteractionPresentationData AAmmoPickup::GetInteractionPresentation_Implementation(const AActor* Interactor) const
{
	if (!IsValid(AmmoDefinition) || AmmoAmount <= 0)
	{
		return {};
	}

	FInteractionPresentationData Presentation;
	Presentation.Title = AmmoDefinition->DisplayName;
	Presentation.Subtitle = NSLOCTEXT("AmmoPickup", "InteractionSubtitle", "Ammunition");
	Presentation.Details = FText::Format(
		NSLOCTEXT("AmmoPickup", "QuantityDetails", "{0} {0}|plural(one=round,other=rounds)"), AmmoAmount);
	Presentation.ActionLabel = NSLOCTEXT("Interaction", "PickUpAction", "Pick up");
	return Presentation;
}
