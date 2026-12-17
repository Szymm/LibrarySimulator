// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/PickableItemBase.h"

#include "Character/PlayerCharacter.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractionComponent.h"

APickableItemBase::APickableItemBase()
{
	PrimaryActorTick.bCanEverTick = true;
	SetReplicates(true);
	SetReplicateMovement(true);
}

void APickableItemBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	if (IsValid(CarryTarget))
	{
		const float DistanceToHoldPoint = FVector::Distance(
			GetActorLocation(),
			CarryTarget->GetComponentLocation()
		);

		if (DistanceToHoldPoint > MaxCarryDistance)
		{
			DropFromHands();
			return;
		}

		UpdateCarryTransform(CarryTarget->GetComponentTransform());
		return;
	}

	if (!bDroppedPhysicsActive)
	{
		return;
	}

	UPrimitiveComponent* RootPrimitive =
		Cast<UPrimitiveComponent>(GetRootComponent());

	if (!RootPrimitive || !RootPrimitive->IsSimulatingPhysics())
	{
		bDroppedPhysicsActive = false;
		return;
	}

	const bool bAlmostStopped =
		RootPrimitive->GetPhysicsLinearVelocity().Size()
			<= SettleLinearSpeed
		&& RootPrimitive->GetPhysicsAngularVelocityInDegrees().Size()
			<= SettleAngularSpeed;

	if (!bAlmostStopped)
	{
		TimeBelowSettleSpeed = 0.0f;
		return;
	}

	TimeBelowSettleSpeed += DeltaSeconds;

	if (TimeBelowSettleSpeed >= SettleDuration)
	{
		RootPrimitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
		RootPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		RootPrimitive->SetSimulatePhysics(false);
		bDroppedPhysicsActive = false;
	}
}

bool APickableItemBase::QueryInteraction_Implementation(const FInteractionContext& Context,
                                                        FInteractionOption& OutOption)
{
	OutOption = FInteractionOption();

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(Context.Instigator);

	if (!IsValid(Character) || !Character->GetCarryComponent())
	{
		return false;
	}

	UCarryComponent* Carry = Character->GetCarryComponent();

	OutOption.ObjectPrompt = GetObjectPrompt();

	if (Carry->GetHeldItem() == this)
	{
		OutOption.InteractionType = ELibraryInteractionType::Drop;
		OutOption.Subject = this;
		OutOption.bAvailable = true;
		return true;
	}

	OutOption.InteractionType = ELibraryInteractionType::PickUp;
	OutOption.Subject = this;
	OutOption.bAvailable =
		Carry->GetHeldItem() == nullptr
		&& CanBePickedUp(Character);

	return true;
}

bool APickableItemBase::HandleInteraction_Implementation(const FInteractionContext& Context,
	const FInteractionOption& Option)
{
	APlayerCharacter* Character =
		Cast<APlayerCharacter>(Context.Instigator);

	if (!IsValid(Character))
	{
		return false;
	}

	if (Option.InteractionType == ELibraryInteractionType::PickUp)
	{
		return CanBePickedUp(Character)
			&& BeginCarry(Character->GetHoldPoint());
	}

	if (Option.InteractionType == ELibraryInteractionType::Drop)
	{
		return DropFromHands();
	}

	return false;
}

bool APickableItemBase::CanBePickedUp_Implementation(APlayerCharacter* Character) const
{
	return IsValid(Character) && CanInteract(Character);
}

bool APickableItemBase::BeginCarry(USceneComponent* HoldPoint)
{
	if (!HasAuthority() || !IsValid(HoldPoint))
	{
		return false;
	}

	UPrimitiveComponent* RootPrimitive =
		Cast<UPrimitiveComponent>(GetRootComponent());

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(HoldPoint->GetOwner());

	if (!RootPrimitive
		|| !Character
		|| !Character->GetCarryComponent()
		|| !Character->GetCarryComponent()->TrySetHeldItem(this))
	{
		return false;
	}

	CarryTarget = HoldPoint;
	bDroppedPhysicsActive = false;
	TimeBelowSettleSpeed = 0.0f;
	SetOwner(Character);

	RootPrimitive->SetSimulatePhysics(false);
	RootPrimitive->SetEnableGravity(false);
	RootPrimitive->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	FHitResult Hit;
	SetActorLocationAndRotation(
		HoldPoint->GetComponentLocation(),
		HoldPoint->GetComponentRotation(),
		true,
		&Hit,
		ETeleportType::None
	);

	return true;
}

void APickableItemBase::UpdateCarryTransform(const FTransform& DesiredTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	FHitResult Hit;
	SetActorLocationAndRotation(
		DesiredTransform.GetLocation(),
		DesiredTransform.GetRotation(),
		true,
		&Hit,
		ETeleportType::None
	);
}

bool APickableItemBase::DropFromHands()
{
	if (!HasAuthority() || !IsValid(CarryTarget))
	{
		return false;
	}

	UPrimitiveComponent* RootPrimitive =
		Cast<UPrimitiveComponent>(GetRootComponent());

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(CarryTarget->GetOwner());

	if (!RootPrimitive || !Character || !Character->GetCarryComponent())
	{
		return false;
	}

	Character->GetCarryComponent()->ClearHeldItem(this);

	CarryTarget = nullptr;
	SetOwner(nullptr);

	RootPrimitive->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	RootPrimitive->SetEnableGravity(true);
	RootPrimitive->SetSimulatePhysics(true);
	RootPrimitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
	RootPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);

	bDroppedPhysicsActive = true;
	TimeBelowSettleSpeed = 0.0f;

	return true;
}
