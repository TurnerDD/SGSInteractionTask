#include "Highlight/HighlightComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UHighlightComponent::UHighlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHighlightComponent::SetHighlighted(bool bHighlighted)
{
	if (bHighlighted == IsHighlighted())
	{
		return;
	}

	if (!bHighlighted)
	{
		for (const auto& Entry : OriginalStates)
		{
			if (UPrimitiveComponent* Target = Entry.Key.Get())
			{
				Target->SetCustomDepthStencilValue(Entry.Value.StencilValue);
				Target->SetRenderCustomDepth(Entry.Value.bRenderCustomDepth);
			}
		}
		OriginalStates.Reset();
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	const int32 HighlightStencil = FMath::Clamp(StencilValue, 1, 255);
	for (const FComponentReference& Reference : HighlightTargets)
	{
		// A reference without a component selector would resolve to the root.
		if ((Reference.ComponentProperty.IsNone() && Reference.PathToComponent.IsEmpty() && !Reference.OverrideComponent.IsValid())
			|| (!Reference.OtherActor.IsExplicitlyNull() && Reference.OtherActor.Get() != Owner))
		{
			continue;
		}

		UPrimitiveComponent* Target = Cast<UPrimitiveComponent>(Reference.GetComponent(Owner));
		if (!IsValid(Target) || Target->GetOwner() != Owner)
		{
			continue;
		}

		const TWeakObjectPtr<UPrimitiveComponent> TargetKey(Target);
		if (OriginalStates.Contains(TargetKey))
		{
			continue;
		}

		OriginalStates.Add(TargetKey, FOriginalState{Target->bRenderCustomDepth != 0, Target->CustomDepthStencilValue});
		Target->SetCustomDepthStencilValue(HighlightStencil);
		Target->SetRenderCustomDepth(true);
	}
}

bool UHighlightComponent::IsHighlighted() const
{
	return !OriginalStates.IsEmpty();
}

void UHighlightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetHighlighted(false);
	Super::EndPlay(EndPlayReason);
}
