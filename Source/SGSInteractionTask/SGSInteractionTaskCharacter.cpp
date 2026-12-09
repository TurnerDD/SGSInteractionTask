// Copyright Epic Games, Inc. All Rights Reserved.

#include "SGSInteractionTaskCharacter.h"
#include "Ammunition/AmmoComponent.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Equipment/EquipmentComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/InteractionComponent.h"
#include "SGSInteractionTask.h"
#include "Weapons/Weapon.h"

ASGSInteractionTaskCharacter::ASGSInteractionTaskCharacter()
{
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));
	EquipmentComponent = CreateDefaultSubobject<UEquipmentComponent>(TEXT("EquipmentComponent"));
	AmmoComponent = CreateDefaultSubobject<UAmmoComponent>(TEXT("AmmoComponent"));

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void ASGSInteractionTaskCharacter::BeginPlay()
{
	Super::BeginPlay();
	NormalFOV = FirstPersonCameraComponent->FieldOfView;
}

void ASGSInteractionTaskCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	if (HasActorBegunPlay() && FirstPersonCameraComponent->IsActive())
	{
		const AWeapon* Weapon = GetEquippedWeapon();
		const float TargetFOV = Weapon && Weapon->IsAiming() ? AimingFOV : NormalFOV;
		const float CurrentFOV = FirstPersonCameraComponent->FieldOfView;
		if (CurrentFOV != TargetFOV)
		{
			FirstPersonCameraComponent->SetFieldOfView(FMath::FInterpTo(CurrentFOV, TargetFOV, DeltaTime, AimInterpolationSpeed));
		}
	}

	Super::CalcCamera(DeltaTime, OutResult);
}

void ASGSInteractionTaskCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ASGSInteractionTaskCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ASGSInteractionTaskCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASGSInteractionTaskCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASGSInteractionTaskCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ASGSInteractionTaskCharacter::LookInput);

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, InteractionComponent.Get(),
				&UInteractionComponent::TryInteract);
		}

		if (DropAction)
		{
			EnhancedInputComponent->BindAction(DropAction, ETriggerEvent::Started, this, &ASGSInteractionTaskCharacter::DropInput);
		}

		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &ASGSInteractionTaskCharacter::FireInput);
		}

		if (AimAction)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &ASGSInteractionTaskCharacter::AimInput, true);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &ASGSInteractionTaskCharacter::AimInput, false);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Canceled, this, &ASGSInteractionTaskCharacter::AimInput, false);
		}

		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &ASGSInteractionTaskCharacter::ReloadInput);
		}
	}
	else
	{
		UE_LOG(LogSGSInteractionTask, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void ASGSInteractionTaskCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void ASGSInteractionTaskCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void ASGSInteractionTaskCharacter::DropInput()
{
	EquipmentComponent->TryDropItem();
}

AWeapon* ASGSInteractionTaskCharacter::GetEquippedWeapon() const
{
	return Cast<AWeapon>(EquipmentComponent->GetEquippedItem());
}

void ASGSInteractionTaskCharacter::FireInput()
{
	if (AWeapon* Weapon = GetEquippedWeapon())
	{
		Weapon->TryFire();
	}
}

void ASGSInteractionTaskCharacter::AimInput(bool bNewAiming)
{
	if (AWeapon* Weapon = GetEquippedWeapon())
	{
		Weapon->SetAiming(bNewAiming);
	}
}

void ASGSInteractionTaskCharacter::ReloadInput()
{
	if (AWeapon* Weapon = GetEquippedWeapon())
	{
		Weapon->TryReload();
	}
}

void ASGSInteractionTaskCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ASGSInteractionTaskCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void ASGSInteractionTaskCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void ASGSInteractionTaskCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}
