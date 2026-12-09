#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractionPresentationData.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

class AActor;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

class SGSINTERACTIONTASK_API IInteractable
{
	GENERATED_BODY()

public:
	/** Checks whether the interactor may interact. Implement as a side-effect-free query. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(const AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AActor* Interactor);

	/** Returns the contextual prompt. Implement as a side-effect-free query. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt(const AActor* Interactor) const;

	/** Returns display text for the current interaction. Implement as a side-effect-free query. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FInteractionPresentationData GetInteractionPresentation(const AActor* Interactor) const;

	/** Legacy priority hook retained for existing Blueprint graphs during migration. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	float GetInteractionPriority() const;

	/** Notifies the actor when it gains or loses interaction focus. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void SetInteractionFocused(bool bFocused);

	virtual bool CanInteract_Implementation(const AActor* Interactor) const
	{
		return false;
	}

	virtual void Interact_Implementation(AActor* Interactor)
	{
	}

	virtual FText GetInteractionPrompt_Implementation(const AActor* Interactor) const
	{
		return FText::GetEmpty();
	}

	virtual FInteractionPresentationData GetInteractionPresentation_Implementation(const AActor* Interactor) const
	{
		return {};
	}

	virtual float GetInteractionPriority_Implementation() const
	{
		return 0.5f;
	}

	virtual void SetInteractionFocused_Implementation(bool bFocused)
	{
	}
};
