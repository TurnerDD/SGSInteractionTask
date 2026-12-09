#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Interaction/InteractionPresentationData.h"
#include "InteractionComponent.generated.h"

class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractionContextChanged, AActor*, Target, const FText&, Prompt);

/** Tracks the eligible actor under the owning player pawn's camera. */
UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class SGSINTERACTIONTASK_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	/** Traces from the current view and interacts with the eligible hit actor. */
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void TryInteract();

	UFUNCTION(BlueprintPure, Category="Interaction")
	AActor* GetCurrentTarget() const;

	UFUNCTION(BlueprintPure, Category="Interaction")
	FText GetCurrentPrompt() const;

	UFUNCTION(BlueprintPure, Category="Interaction")
	FInteractionPresentationData GetCurrentPresentation() const;

	/** Broadcast when the scanned target, prompt, or presentation changes. A null target clears the context. */
	UPROPERTY(BlueprintAssignable, Category="Interaction")
	FOnInteractionContextChanged OnInteractionContextChanged;

	UFUNCTION(BlueprintPure, Category="Interaction|Debug")
	bool IsDebugVisualizationAvailable() const;

	UFUNCTION(BlueprintCallable, Category="Interaction|Debug")
	void ToggleDebugVisualization();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditAnywhere, Category="Interaction", meta=(ClampMin="0.0", Units="cm"))
	float InteractionRange = 400.0f;

	/** Radius of the fallback sphere sweep. Zero disables sweep assistance. */
	UPROPERTY(EditAnywhere, Category="Interaction", meta=(ClampMin="0.0", Units="cm"))
	float SweepRadius = 25.0f;

	UPROPERTY(EditAnywhere, Category="Interaction", meta=(ClampMin="0.01", Units="s"))
	float ScanInterval = 0.05f;

	UPROPERTY(EditAnywhere, Category="Interaction|Prioritization", meta=(ClampMin="0.0"))
	float AlignmentWeight = 0.60f;

	UPROPERTY(EditAnywhere, Category="Interaction|Prioritization", meta=(ClampMin="0.0"))
	float DistanceWeight = 0.25f;

	UPROPERTY(EditAnywhere, Category="Interaction|Prioritization", meta=(ClampMin="0.0"))
	float PriorityWeight = 0.15f;

	UPROPERTY(EditAnywhere, Category="Interaction|Debug")
	bool bEnableDebugVisualization = false;

	void ScanForTarget();
	AActor* FindInteractionTarget(bool bDrawScan) const;

	FTimerHandle ScanTimerHandle;
	TWeakObjectPtr<AActor> CurrentTarget;
	FText CurrentPrompt;
	FInteractionPresentationData CurrentPresentation;
};
