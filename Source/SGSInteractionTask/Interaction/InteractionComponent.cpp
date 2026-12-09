#include "Interaction/InteractionComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/Interactable.h"
#include "TimerManager.h"

#if !UE_BUILD_SHIPPING
#include "DrawDebugHelpers.h"
#endif

namespace
{
	bool HasUsableContact(const FHitResult& Hit, const FVector& ViewLocation)
	{
		return !Hit.bStartPenetrating && !Hit.ImpactPoint.ContainsNaN() && !Hit.ImpactPoint.Equals(ViewLocation);
	}

	void NotifyFocusChanged(AActor* Target, bool bFocused)
	{
		if (IsValid(Target) && !Target->IsActorBeingDestroyed())
		{
			IInteractable::Execute_SetInteractionFocused(Target, bFocused);
		}
	}

	bool HasSameDisplayText(const FText& Left, const FText& Right)
	{
		return Left.ToString().Equals(Right.ToString(), ESearchCase::CaseSensitive);
	}
}

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		FTimerManagerTimerParameters TimerParameters;
		TimerParameters.bLoop = true;
		TimerParameters.bMaxOncePerFrame = true;
		World->GetTimerManager().SetTimer(ScanTimerHandle, this, &UInteractionComponent::ScanForTarget,
			FMath::Max(ScanInterval, 0.01f), TimerParameters);
	}
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ScanTimerHandle);
	}

	const TWeakObjectPtr<AActor> PreviousTarget = CurrentTarget;
	CurrentTarget.Reset();
	CurrentPrompt = FText::GetEmpty();
	CurrentPresentation = {};
	Super::EndPlay(EndPlayReason);
	NotifyFocusChanged(PreviousTarget.Get(), false);
}

void UInteractionComponent::TryInteract()
{
	if (!HasBegunPlay())
	{
		return;
	}

	if (AActor* Target = FindInteractionTarget(false))
	{
		IInteractable::Execute_Interact(Target, GetOwner());
	}
}

AActor* UInteractionComponent::GetCurrentTarget() const
{
	return CurrentTarget.Get();
}

FText UInteractionComponent::GetCurrentPrompt() const
{
	return CurrentTarget.IsValid() ? CurrentPrompt : FText::GetEmpty();
}

FInteractionPresentationData UInteractionComponent::GetCurrentPresentation() const
{
	return CurrentTarget.IsValid() ? CurrentPresentation : FInteractionPresentationData{};
}

void UInteractionComponent::ScanForTarget()
{
	AActor* Target = FindInteractionTarget(true);
	const TWeakObjectPtr<AActor> NewTarget = Target;
	FText NewPrompt;
	FInteractionPresentationData NewPresentation;
	if (Target)
	{
		const AActor* Interactor = GetOwner();
		NewPrompt = IInteractable::Execute_GetInteractionPrompt(Target, Interactor);
		NewPresentation = IInteractable::Execute_GetInteractionPresentation(Target, Interactor);
		if (NewPresentation.ActionLabel.IsEmpty())
		{
			NewPresentation.ActionLabel = NewPrompt;
		}
	}

	// Compare weak identities so clearing a destroyed target still counts as a change.
	const bool bTargetChanged = !CurrentTarget.HasSameIndexAndSerialNumber(NewTarget);
	if (!bTargetChanged && HasSameDisplayText(CurrentPrompt, NewPrompt)
		&& HasSameDisplayText(CurrentPresentation.Title, NewPresentation.Title)
		&& HasSameDisplayText(CurrentPresentation.Subtitle, NewPresentation.Subtitle)
		&& HasSameDisplayText(CurrentPresentation.Details, NewPresentation.Details)
		&& HasSameDisplayText(CurrentPresentation.ActionLabel, NewPresentation.ActionLabel))
	{
		return;
	}

	if (bTargetChanged)
	{
		AActor* PreviousTarget = CurrentTarget.Get();
		CurrentTarget.Reset();
		NotifyFocusChanged(PreviousTarget, false);
		if (!HasBegunPlay())
		{
			return;
		}
	}

	CurrentTarget = NewTarget.Get();
	CurrentPrompt = CurrentTarget.IsValid() ? MoveTemp(NewPrompt) : FText::GetEmpty();
	CurrentPresentation = CurrentTarget.IsValid() ? MoveTemp(NewPresentation) : FInteractionPresentationData{};
	if (bTargetChanged)
	{
		NotifyFocusChanged(CurrentTarget.Get(), true);
	}
	if (HasBegunPlay())
	{
		OnInteractionContextChanged.Broadcast(GetCurrentTarget(), GetCurrentPrompt());
	}
}

AActor* UInteractionComponent::FindInteractionTarget(bool bDrawScan) const
{
	const UWorld* World = GetWorld();
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Controller = IsValid(Pawn) ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!World || !IsValid(Controller) || !Controller->IsLocalController() || InteractionRange <= 0.0f)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDirection = ViewRotation.Vector();
	const FVector TraceEnd = ViewLocation + ViewDirection * InteractionRange;
	const double RangeSquared = FMath::Square(static_cast<double>(InteractionRange));
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractionTrace), false, Pawn);

	const auto IsEligibleHit = [&](const FHitResult& Hit)
	{
		AActor* Actor = Hit.GetActor();
		if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || !Actor->Implements<UInteractable>()
			|| !HasUsableContact(Hit, ViewLocation))
		{
			return false;
		}

		const FVector ToContact = Hit.ImpactPoint - ViewLocation;
		return ToContact.SizeSquared() <= RangeSquared && FVector::DotProduct(ToContact, ViewDirection) >= 0.0
			&& IInteractable::Execute_CanInteract(Actor, Pawn);
	};

	FHitResult DirectHit;
	const bool bDirectHit = World->LineTraceSingleByChannel(DirectHit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams);
	const FHitResult* SelectedHit = bDirectHit && IsEligibleHit(DirectHit) ? &DirectHit : nullptr;

	TArray<FHitResult> SweepHits;
#if !UE_BUILD_SHIPPING && ENABLE_DRAW_DEBUG
	const bool bDraw = bDrawScan && bEnableDebugVisualization;
	TArray<const FHitResult*> VisibleSweepHits;
#endif
	const bool bSwept = !SelectedHit && SweepRadius > UE_KINDA_SMALL_NUMBER;
	if (bSwept)
	{
		FCollisionQueryParams SweepParams(SCENE_QUERY_STAT(InteractionSweep), false, Pawn);
		SweepParams.bFindInitialOverlaps = false;
		const FCollisionObjectQueryParams ObjectTypes(FCollisionObjectQueryParams::AllObjects);
		World->SweepMultiByObjectType(SweepHits, ViewLocation, TraceEnd, FQuat::Identity, ObjectTypes,
			FCollisionShape::MakeSphere(SweepRadius), SweepParams);

		for (const FHitResult& Hit : SweepHits)
		{
			if (!IsEligibleHit(Hit))
			{
				continue;
			}

			FHitResult Blocker;
			const bool bBlocked = World->LineTraceSingleByChannel(Blocker, ViewLocation, Hit.ImpactPoint, ECC_Visibility, QueryParams);
			if (!bBlocked || (Blocker.GetActor() == Hit.GetActor() && !Blocker.bStartPenetrating))
			{
				if (!SelectedHit)
				{
					SelectedHit = &Hit;
				}
#if !UE_BUILD_SHIPPING && ENABLE_DRAW_DEBUG
				if (bDraw)
				{
					VisibleSweepHits.Add(&Hit);
				}
#endif
			}
		}
	}

#if !UE_BUILD_SHIPPING && ENABLE_DRAW_DEBUG
	if (bDraw)
	{
		const float Lifetime = FMath::Min(World->GetTimerManager().GetTimerRate(ScanTimerHandle), 0.1f);
		const FVector DirectEnd = bDirectHit ? FMath::Lerp(ViewLocation, TraceEnd, DirectHit.Time) : TraceEnd;
		DrawDebugLine(World, ViewLocation, DirectEnd, SelectedHit == &DirectHit ? FColor::Green : FColor::Red,
			false, Lifetime);
		if (bSwept)
		{
			DrawDebugCapsule(World, (ViewLocation + TraceEnd) * 0.5, InteractionRange * 0.5f + SweepRadius, SweepRadius,
				FQuat::FindBetweenNormals(FVector::UpVector, ViewDirection), FColor::Blue, false, Lifetime);
		}

		TSet<const AActor*> LabeledActors;
		const auto DrawHit = [&](const FHitResult& Hit, bool bValid)
		{
			const AActor* Actor = Hit.GetActor();
			if (!IsValid(Actor) || !Actor->Implements<UInteractable>() || !HasUsableContact(Hit, ViewLocation)
				|| LabeledActors.Contains(Actor))
			{
				return;
			}
			LabeledActors.Add(Actor);

			const bool bSelected = &Hit == SelectedHit;
			const FColor Color = bSelected ? FColor::Green : (bValid ? FColor::Yellow : FColor::Red);
			const TCHAR* Status = bSelected ? TEXT("Selected") : (bValid ? TEXT("Candidate") : TEXT("Rejected"));
			DrawDebugPoint(World, Hit.ImpactPoint, 10.0f, Color, false, Lifetime, SDPG_Foreground);

			FVector BoundsCenter;
			FVector BoundsExtent;
			Actor->GetActorBounds(true, BoundsCenter, BoundsExtent);
			const FString Label = FString::Printf(TEXT("%s | %.0f cm\n%s | %s"), *Actor->GetActorNameOrLabel(),
				FVector::Dist(ViewLocation, Hit.ImpactPoint), &Hit == &DirectHit ? TEXT("Direct Hit") : TEXT("Sweep Assist"),
				Status);
			DrawDebugString(World, BoundsCenter + FVector(0.0, 0.0, BoundsExtent.Z + 12.0), Label,
				nullptr, Color, Lifetime, true);
		};

		// Draw accepted contacts first so a rejected contact cannot override the actor's status.
		if (SelectedHit)
		{
			DrawHit(*SelectedHit, true);
		}
		for (const FHitResult* Hit : VisibleSweepHits)
		{
			DrawHit(*Hit, true);
		}
		if (bDirectHit)
		{
			DrawHit(DirectHit, false);
		}
		for (const FHitResult& Hit : SweepHits)
		{
			DrawHit(Hit, false);
		}
	}
#endif

	return SelectedHit ? SelectedHit->GetActor() : nullptr;
}
