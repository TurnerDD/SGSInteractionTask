#pragma once

#include "CoreMinimal.h"
#include "InteractionPresentationData.generated.h"

USTRUCT(BlueprintType)
struct SGSINTERACTIONTASK_API FInteractionPresentationData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FText Title;

	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FText Subtitle;

	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FText Details;

	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FText ActionLabel;
};
