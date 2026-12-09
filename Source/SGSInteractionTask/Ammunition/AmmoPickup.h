#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "AmmoPickup.generated.h"

class UAmmoComponent;
class UAmmoDefinition;
class UStaticMeshComponent;

UCLASS(Blueprintable, PrioritizeCategories = (Ammunition), AutoExpandCategories = (Ammunition))
class SGSINTERACTIONTASK_API AAmmoPickup : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AAmmoPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual bool CanInteract_Implementation(const AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionPrompt_Implementation(const AActor* Interactor) const override;
	virtual FInteractionPresentationData GetInteractionPresentation_Implementation(const AActor* Interactor) const override;

private:
	UAmmoComponent* FindAmmoRecipient(const AActor* Interactor) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammunition", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAmmoDefinition> AmmoDefinition;

	/** Ammunition remaining in this pickup. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammunition", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 AmmoAmount = 30;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ammunition", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> AmmoMesh;

	bool bTransferInProgress = false;
};
