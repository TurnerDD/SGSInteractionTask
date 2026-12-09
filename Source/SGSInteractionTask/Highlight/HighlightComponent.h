#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "HighlightComponent.generated.h"

class UPrimitiveComponent;

/** Temporarily applies a Custom Depth stencil to selected primitives on the owning actor. */
UCLASS(ClassGroup = (Rendering), meta = (BlueprintSpawnableComponent))
class SGSINTERACTIONTASK_API UHighlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHighlightComponent();

	UFUNCTION(BlueprintCallable, Category = "Highlight")
	void SetHighlighted(bool bHighlighted);

	UFUNCTION(BlueprintPure, Category = "Highlight")
	bool IsHighlighted() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
	TArray<FComponentReference> HighlightTargets;

	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (ClampMin = "1", ClampMax = "255"))
	int32 StencilValue = 1;

	struct FOriginalState
	{
		bool bRenderCustomDepth;
		int32 StencilValue;
	};

	TMap<TWeakObjectPtr<UPrimitiveComponent>, FOriginalState> OriginalStates;
};
