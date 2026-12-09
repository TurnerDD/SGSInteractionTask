#include "Equipment/EquipmentComponent.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Equipment/Equippable.h"
#include "GameFramework/Actor.h"
#include "PhysicsEngine/BodySetup.h"
#include "Templates/UnrealTemplate.h"

namespace
{
	struct FBodyVelocity
	{
		FName BoneName;
		FVector Linear;
		FVector Angular;
	};

	bool CaptureBodyVelocities(UPrimitiveComponent& Root, TArray<FBodyVelocity>& Velocities)
	{
		if (USkeletalMeshComponent* SkeletalRoot = Cast<USkeletalMeshComponent>(&Root))
		{
			// The component can only round-trip bodies whose simulation follows its flag.
			bool bCanRestoreSimulation = true;
			SkeletalRoot->ForEachBodyBelow(NAME_None, /*bIncludeSelf=*/true, /*bSkipCustomType=*/false, [&](FBodyInstance* Body)
			{
				const UBodySetup* Setup = Body ? Body->GetBodySetup() : nullptr;
				if (!Setup || !Body->IsValidBodyInstance())
				{
					return;
				}

				const bool bSimulating = SkeletalRoot->IsSimulatingPhysics(Setup->BoneName);
				if (Setup->PhysicsType == PhysType_Default)
				{
					bCanRestoreSimulation &= Body->bSimulatePhysics == Root.BodyInstance.bSimulatePhysics;
				}
				else
				{
					bCanRestoreSimulation &= !bSimulating;
				}
				if (bSimulating)
				{
					Velocities.Add({Setup->BoneName, Body->GetUnrealWorldVelocity(), Body->GetUnrealWorldAngularVelocityInRadians()});
				}
			});
			return bCanRestoreSimulation;
		}

		if (Root.IsSimulatingPhysics())
		{
			Velocities.Add({NAME_None, Root.GetPhysicsLinearVelocity(), Root.GetPhysicsAngularVelocityInRadians()});
		}
		return true;
	}

	bool IsPhysicsSuspended(UPrimitiveComponent& Root)
	{
		const FBodyInstance* RootBody = Root.GetBodyInstance(NAME_None, false);
		return !Root.IsAnySimulatingPhysics() && (!RootBody || !RootBody->bSimulatePhysics);
	}

	void SuspendRootPhysics(UPrimitiveComponent& Root)
	{
		Root.SetSimulatePhysics(false);
		if (IsValid(&Root) && IsPhysicsSuspended(Root))
		{
			Root.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	void RestoreItemPlacement(USceneComponent& Root, USceneComponent* Parent, FName Socket, const FTransform& Transform)
	{
		if (!IsValid(Parent) || !Parent->IsRegistered()
			|| !Root.AttachToComponent(Parent, FAttachmentTransformRules::KeepWorldTransform, Socket))
		{
			if (IsValid(&Root))
			{
				Root.DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			}
		}
		if (IsValid(&Root) && Root.IsRegistered())
		{
			Root.SetWorldTransform(Transform, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

void UEquipmentComponent::FRootPhysicsState::Restore() const
{
	UPrimitiveComponent* Primitive = Root.Get();
	if (!Primitive)
	{
		return;
	}

	// SetCollisionEnabled switches named profiles to Custom without clearing their responses.
	Primitive->SetCollisionProfileName(CollisionProfile, false);
	if (Primitive->GetCollisionObjectType() != ObjectType)
	{
		Primitive->SetCollisionObjectType(ObjectType);
	}
	Primitive->SetCollisionResponseToChannels(CollisionResponses);
	Primitive->SetCollisionEnabled(CollisionEnabled);
	if (Root.IsValid() && Primitive->BodyInstance.bSimulatePhysics != bSimulatePhysics)
	{
		Primitive->SetSimulatePhysics(bSimulatePhysics);
	}
}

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
	return !bEquipmentChangeInProgress && IsEquipCandidate(Item);
}

bool UEquipmentComponent::IsEquipCandidate(AActor* Item) const
{
	const USceneComponent* Target = AttachmentTarget.Get();
	if (!HasBegunPlay() || !IsValidAttachmentTarget(Target)
		|| !IsValid(Item) || Item == GetOwner() || Item == GetEquippedItem() || Item->IsActorBeingDestroyed()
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
	if (bEquipmentChangeInProgress)
	{
		return false;
	}

	// Blueprint callbacks can read the slot without starting a nested transition.
	const TGuardValue<bool> ChangeGuard(bEquipmentChangeInProgress, true);
	if (!IsEquipCandidate(Item))
	{
		return false;
	}

	AActor* Owner = GetOwner();
	AActor* OutgoingItem = GetEquippedItem();
	USceneComponent* Target = AttachmentTarget.Get();
	USceneComponent* ItemRoot = IsValid(Item) ? Item->GetRootComponent() : nullptr;
	if (!HasBegunPlay() || !IsValidAttachmentTarget(Target) || !IsValid(ItemRoot)
		|| !ItemRoot->IsRegistered() || Item->IsActorBeingDestroyed())
	{
		return false;
	}

	FTransform DropTransform;
	FVector DropVelocity = FVector::ZeroVector;
	if (OutgoingItem && !FindDropPlacement(*Owner, *OutgoingItem, DropTransform, DropVelocity))
	{
		return false;
	}

	const TWeakObjectPtr<USceneComponent> PreviousRoot = ItemRoot;
	const TWeakObjectPtr<USceneComponent> PreviousParent = ItemRoot->GetAttachParent();
	const FName PreviousSocket = ItemRoot->GetAttachSocketName();
	const FTransform PreviousTransform = ItemRoot->GetComponentTransform();

	FRootPhysicsState RootPhysics;
	TArray<FBodyVelocity> PreviousVelocities;
	UPrimitiveComponent* PrimitiveRoot = Cast<UPrimitiveComponent>(ItemRoot);
	if (PrimitiveRoot)
	{
		// A welded root shares another component's body.
		if (PrimitiveRoot->IsWelded() || !CaptureBodyVelocities(*PrimitiveRoot, PreviousVelocities))
		{
			return false;
		}
		RootPhysics = {PrimitiveRoot, PrimitiveRoot->GetCollisionProfileName(),
			PrimitiveRoot->BodyInstance.GetCollisionEnabled(false), PrimitiveRoot->GetCollisionObjectType(),
			PrimitiveRoot->GetCollisionResponseToChannels(), PrimitiveRoot->BodyInstance.bSimulatePhysics != 0};
	}

	const auto IsItemRootValid = [&]()
	{
		return IsValid(Item) && !Item->IsActorBeingDestroyed() && PreviousRoot.IsValid()
			&& Item->GetRootComponent() == ItemRoot && ItemRoot->IsRegistered();
	};

	// Collision changes and attachment can invoke overlap callbacks.
	const auto IsReadyToEquip = [&]()
	{
		return HasBegunPlay() && IsItemRootValid() && IsValidAttachmentTarget(Target)
			&& (!PrimitiveRoot || (IsPhysicsSuspended(*PrimitiveRoot)
				&& PrimitiveRoot->BodyInstance.GetCollisionEnabled(false) == ECollisionEnabled::NoCollision));
	};
	const auto IsIncomingAttached = [&]()
	{
		return IsReadyToEquip() && ItemRoot->GetAttachParent() == Target;
	};

	const auto RestoreIncomingItem = [&]()
	{
		if (IsItemRootValid())
		{
			RestoreItemPlacement(*ItemRoot, PreviousParent.Get(), PreviousSocket, PreviousTransform);
		}
		if (IsItemRootValid() && PrimitiveRoot)
		{
			RootPhysics.Restore();
			if (IsItemRootValid())
			{
				for (const FBodyVelocity& Velocity : PreviousVelocities)
				{
					PrimitiveRoot->SetPhysicsLinearVelocity(Velocity.Linear, false, Velocity.BoneName);
					PrimitiveRoot->SetPhysicsAngularVelocityInRadians(Velocity.Angular, false, Velocity.BoneName);
				}
			}
		}
	};

	if (PrimitiveRoot)
	{
		SuspendRootPhysics(*PrimitiveRoot);
	}

	if (!IsReadyToEquip() || !Item->AttachToComponent(Target, FAttachmentTransformRules::SnapToTargetNotIncludingScale)
		|| !IsIncomingAttached() || GetEquippedItem() != OutgoingItem)
	{
		RestoreIncomingItem();
		return false;
	}

	if (OutgoingItem)
	{
		const FRootPhysicsState OutgoingPhysics = EquippedRootPhysics;
		if (!ReleaseItem(*OutgoingItem, OutgoingPhysics, DropTransform, DropVelocity))
		{
			RestoreIncomingItem();
			return false;
		}

		// The outgoing collision change can invalidate the incoming attachment through a callback.
		if (!IsIncomingAttached())
		{
			if (GetEquippedItem() == OutgoingItem && IsValidAttachmentTarget(Target))
			{
				if (UPrimitiveComponent* Primitive = OutgoingPhysics.Root.Get())
				{
					SuspendRootPhysics(*Primitive);
				}
				if (!OutgoingItem->AttachToComponent(Target, FAttachmentTransformRules::SnapToTargetNotIncludingScale))
				{
					OutgoingPhysics.Restore();
				}
			}
			RestoreIncomingItem();
			return false;
		}
	}

	EquippedRootPhysics = RootPhysics;
	EquippedItem = Item;
	if (OutgoingItem)
	{
		IEquippable::Execute_OnUnequipped(OutgoingItem, Owner);
		if (GetEquippedItem() != Item || !IsIncomingAttached())
		{
			return false;
		}
	}

	IEquippable::Execute_OnEquipped(Item, Owner);
	if (GetEquippedItem() != Item)
	{
		EquippedRootPhysics = {};
		return false;
	}
	OnEquipmentChanged.Broadcast(OutgoingItem, Item);
	return true;
}

bool UEquipmentComponent::FindDropPlacement(const AActor& Owner, const AActor& Item, FTransform& OutTransform,
	FVector& OutVelocity) const
{
	const UWorld* World = GetWorld();
	const USceneComponent* ItemRoot = Item.GetRootComponent();
	if (!World || !IsValid(ItemRoot) || !ItemRoot->IsRegistered() || ItemRoot->Mobility != EComponentMobility::Movable)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Owner.GetActorEyesViewPoint(ViewLocation, ViewRotation);
	const double ViewYaw = FMath::IsFinite(ViewRotation.Yaw) ? ViewRotation.Yaw : Owner.GetActorRotation().Yaw;
	const FVector Forward = FRotator(0.0, ViewYaw, 0.0).Vector();
	const FVector DropOffset = Forward * DropForwardDistance + FVector::UpVector * DropVerticalOffset;

	const FBox Bounds = ItemRoot->IsA<UPrimitiveComponent>()
		? ItemRoot->CalcBounds(ItemRoot->GetComponentTransform()).GetBox()
		: Item.GetComponentsBoundingBox(/*bNonColliding=*/true);
	constexpr float Clearance = 2.0f;
	const FVector CenterOffset = Bounds.IsValid ? Bounds.GetCenter() - Item.GetActorLocation() : FVector::ZeroVector;
	const FVector BoundsExtent = Bounds.IsValid ? Bounds.GetExtent() : FVector::ZeroVector;
	const FVector HalfExtent = BoundsExtent.ComponentMax(FVector(5.0)) + FVector(Clearance);
	const FCollisionShape Shape = FCollisionShape::MakeBox(HalfExtent);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EquipmentDrop), /*bTraceComplex=*/false, &Owner);
	QueryParams.AddIgnoredActor(&Item);
	// Match world-item blockers. The interaction box profile ignores the PhysicsBody channel.
	FCollisionResponseParams Responses(ECR_Ignore);
	Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
	Responses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
	Responses.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Block);

	FVector DropCenter = ViewLocation + DropOffset;
	FHitResult Hit;
	if (World->SweepSingleByChannel(Hit, ViewLocation, DropCenter, FQuat::Identity, ECC_PhysicsBody,
		Shape, QueryParams, Responses))
	{
		if (Hit.bStartPenetrating)
		{
			return false;
		}
		DropCenter = ViewLocation + DropOffset.GetSafeNormal() * FMath::Max(0.0f, Hit.Distance - Clearance);
	}

	// Check horizontal separation from the owner's collision cylinder even though the query ignores the owner.
	const FVector Separation = (DropCenter - Owner.GetActorLocation()).GetAbs();
	const FVector2D Gap(FMath::Max(0.0, Separation.X - HalfExtent.X), FMath::Max(0.0, Separation.Y - HalfExtent.Y));
	if (Gap.SizeSquared() <= FMath::Square(Owner.GetSimpleCollisionRadius())
		|| World->OverlapBlockingTestByChannel(DropCenter, FQuat::Identity, ECC_PhysicsBody, Shape, QueryParams, Responses))
	{
		return false;
	}

	OutTransform = Item.GetActorTransform();
	OutTransform.SetLocation(DropCenter - CenterOffset);
	OutVelocity = Forward * DropForwardSpeed + FVector::UpVector * DropUpwardSpeed;
	return true;
}

bool UEquipmentComponent::ReleaseItem(AActor& Item, const FRootPhysicsState& RootPhysics, const FTransform& DropTransform,
	const FVector& LinearVelocity)
{
	USceneComponent* Root = Item.GetRootComponent();
	if (!IsValid(Root) || !Root->IsRegistered()
		|| (Root->IsA<UPrimitiveComponent>() && RootPhysics.Root.Get() != Root))
	{
		return false;
	}

	const TWeakObjectPtr<USceneComponent> PreviousParent = Root->GetAttachParent();
	const FName PreviousSocket = Root->GetAttachSocketName();
	const FTransform PreviousTransform = Root->GetComponentTransform();
	const auto IsRootCurrent = [&]()
	{
		return IsValid(&Item) && !Item.IsActorBeingDestroyed() && IsValid(Root)
			&& Item.GetRootComponent() == Root && Root->IsRegistered();
	};

	Item.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	if (!IsRootCurrent() || Root->GetAttachParent())
	{
		return false;
	}

	Item.SetActorTransform(DropTransform, /*bSweep=*/false, nullptr, ETeleportType::TeleportPhysics);
	if (!IsRootCurrent())
	{
		return false;
	}
	if (Root->GetAttachParent() || !Root->GetComponentTransform().Equals(DropTransform))
	{
		RestoreItemPlacement(*Root, PreviousParent.Get(), PreviousSocket, PreviousTransform);
		return false;
	}

	if (RootPhysics.Root.Get() == Root)
	{
		RootPhysics.Restore();
		if (UPrimitiveComponent* PrimitiveRoot = RootPhysics.Root.Get();
			PrimitiveRoot && RootPhysics.bSimulatePhysics && PrimitiveRoot->IsAnySimulatingPhysics())
		{
			PrimitiveRoot->SetAllPhysicsLinearVelocity(LinearVelocity);
			PrimitiveRoot->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		}
	}
	return IsRootCurrent() && !Root->GetAttachParent();
}

bool UEquipmentComponent::TryDropItem()
{
	AActor* Owner = GetOwner();
	AActor* PreviousItem = GetEquippedItem();
	if (!HasBegunPlay() || bEquipmentChangeInProgress || !IsValid(Owner) || Owner->IsActorBeingDestroyed()
		|| !PreviousItem)
	{
		return false;
	}

	FTransform DropTransform;
	FVector LinearVelocity = FVector::ZeroVector;
	if (!FindDropPlacement(*Owner, *PreviousItem, DropTransform, LinearVelocity))
	{
		return false;
	}

	const TGuardValue<bool> ChangeGuard(bEquipmentChangeInProgress, true);
	const FRootPhysicsState RootPhysics = EquippedRootPhysics;
	if (!ReleaseItem(*PreviousItem, RootPhysics, DropTransform, LinearVelocity))
	{
		return false;
	}
	EquippedRootPhysics = {};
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
	EquippedRootPhysics = {};
	AttachmentTarget.Reset();
	Super::EndPlay(EndPlayReason);
}
