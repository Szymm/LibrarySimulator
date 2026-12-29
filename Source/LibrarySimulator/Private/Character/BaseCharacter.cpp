
// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Character/BaseCharacter.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Attributes/BaseAttributeSet.h"
#include "Character/CharacterMovementDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	ACharacter::SetReplicateMovement(true);

	GetMesh()->SetCollisionProfileName(TEXT("NoCollision"));
	GetMesh()->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	AttributeSet = CreateDefaultSubobject<UBaseAttributeSet>(TEXT("BaseAttributeSet"));
}

UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitializeAbilityActorInfo();
}

void ABaseCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	InitializeAbilityActorInfo();
}

const UCharacterMovementDataAsset* ABaseCharacter::GetMovementData() const
{
	return MovementData;
}

void ABaseCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	ApplyMovementConfiguration();

	if (InitialBodyAnimation)
	{
		GetMesh()->PlayAnimation(InitialBodyAnimation, true);
	}
}

void ABaseCharacter::InitializeAbilityActorInfo()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("GAS initialized | Owner: %s | Avatar: %s | Role: %s"),
		*GetNameSafe(AbilitySystemComponent->GetOwner()),
		*GetNameSafe(AbilitySystemComponent->GetAvatarActor()),
		*UEnum::GetValueAsString(GetLocalRole())
	);
}

void ABaseCharacter::ApplyMovementConfiguration() const
{
	if (!MovementData)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s has no MovementData assigned."), *GetName());
		return;
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();

	Movement->MaxWalkSpeed = MovementData->WalkSpeed;
	Movement->MaxWalkSpeedCrouched = MovementData->CrouchSpeed;
	Movement->JumpZVelocity = MovementData->JumpVelocity;
	Movement->AirControl = MovementData->AirControl;
	Movement->RotationRate = FRotator(0.0f, MovementData->RotationRate, 0.0f);
	Movement->GravityScale = MovementData->GravityScale;
	Movement->MaxAcceleration = MovementData->Acceleration;
	Movement->BrakingDecelerationWalking = MovementData->BrakingDecelerationWalking;
	Movement->GroundFriction = MovementData->GroundFriction;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->bOrientRotationToMovement = MovementData->bOrientRotationToMovement;
	Movement->CrouchedHalfHeight = MovementData->CrouchedHalfHeight;
}
