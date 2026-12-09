#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "EquipmentComponent.generated.h"

class AActor;
class UPrimitiveComponent;
class USceneComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipmentChanged, AActor*, PreviousItem, AActor*, NewItem);

/**
 * Tracks one equipped actor for this component's owner during play.
 * The slot does not manage actor lifetime. Successfully release an item before destroying or transferring it.
 */
UCLASS(ClassGroup = (Equipment), meta = (BlueprintSpawnableComponent))
class SGSINTERACTIONTASK_API UEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEquipmentComponent();

	/** Sets the owner's registered attachment target while the slot is empty. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool SetAttachmentTarget(USceneComponent* Target);

	UFUNCTION(BlueprintPure, Category = "Equipment")
	AActor* GetEquippedItem() const;

	/** Checks item eligibility. A replacement's drop space is checked when equipping. */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	bool CanEquipItem(AActor* Item) const;

	/** Equips the item, dropping the current one if the slot is occupied. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryEquipItem(AActor* Item);

	/** Releases the equipped item at a clear position in front of the owner. */
	UFUNCTION(BlueprintCallable, Category = "Equipment|Dropping")
	bool TryDropItem();

	/** Broadcast after the slot changes and its item notifications are sent. */
	UPROPERTY(BlueprintAssignable, Category = "Equipment")
	FOnEquipmentChanged OnEquipmentChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FRootPhysicsState
	{
		TWeakObjectPtr<UPrimitiveComponent> Root;
		FName CollisionProfile;
		ECollisionEnabled::Type CollisionEnabled = ECollisionEnabled::NoCollision;
		ECollisionChannel ObjectType = ECC_WorldStatic;
		FCollisionResponseContainer CollisionResponses;
		bool bSimulatePhysics = false;

		void Restore() const;
	};

	bool IsValidAttachmentTarget(const USceneComponent* Target) const;
	bool IsEquipCandidate(AActor* Item) const;
	bool FindDropPlacement(const AActor& Owner, const AActor& Item, FTransform& OutTransform, FVector& OutVelocity) const;
	static bool ReleaseItem(AActor& Item, const FRootPhysicsState& RootPhysics, const FTransform& DropTransform,
		const FVector& LinearVelocity);
	void CommitEquipmentChange(AActor* PreviousItem, AActor* NewItem, const FRootPhysicsState& RootPhysics);

	UPROPERTY(EditAnywhere, Category = "Equipment|Dropping", meta = (ClampMin = "0.0", Units = "cm"))
	float DropForwardDistance = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Equipment|Dropping", meta = (Units = "cm"))
	float DropVerticalOffset = -25.0f;

	UPROPERTY(EditAnywhere, Category = "Equipment|Dropping", meta = (ClampMin = "0.0", Units = "cm/s"))
	float DropForwardSpeed = 200.0f;

	UPROPERTY(EditAnywhere, Category = "Equipment|Dropping", meta = (ClampMin = "0.0", Units = "cm/s"))
	float DropUpwardSpeed = 80.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<USceneComponent> AttachmentTarget;

	UPROPERTY(Transient)
	TObjectPtr<AActor> EquippedItem;

	FRootPhysicsState EquippedRootPhysics;
	bool bEquipmentChangeInProgress = false;
};
