// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractableBase.h"

#include "Character/PlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "Interaction/LibInteractionCollisionComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"

AInteractableBase::AInteractableBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ObjectMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObjectMesh"));
	ObjectMesh->SetupAttachment(SceneRoot);
	ObjectMesh->SetRelativeScale3D(FVector(0.3f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMesh.Succeeded())
	{
		ObjectMesh->SetStaticMesh(CubeMesh.Object);
	}

	// Physical collision used when sweeping the held item.
	ObjectMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ObjectMesh->SetCollisionObjectType(ECC_WorldDynamic);
	ObjectMesh->SetCollisionResponseToAllChannels(ECR_Block);
	ObjectMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	ObjectMesh->SetSimulatePhysics(false);

	LibInteractionBox =
		CreateDefaultSubobject<ULibInteractionBoxComponent>(
			TEXT("LibInteractionBox")
		);
	LibInteractionBox->SetupAttachment(ObjectMesh);
}

bool AInteractableBase::QueryInteraction_Implementation(
	const FInteractionContext& Context,
	FInteractionOption& OutOption)
{
	// The base class offers no action by default.
	// BP_InteractableBase or a child Blueprint can override this
	// and return one context-appropriate option.
	OutOption = FInteractionOption();
	return false;
}

bool AInteractableBase::HandleInteraction_Implementation(
	const FInteractionContext& Context,
	const FInteractionOption& Option)
{
	// The base target intentionally performs no action. Concrete receivers
	// decide what the single context-appropriate option does.
	return false;
}

bool AInteractableBase::CanInteract_Implementation(
	const APlayerCharacter* InteractingCharacter) const
{
	if (!IsValid(InteractingCharacter) || !bIsInteractable)
	{
		return false;
	}

	// Role validation can be added here when role rules are ready.
	return true;
}

void AInteractableBase::Interact_Implementation(
	APlayerCharacter* InteractingCharacter)
{
	// Base class has no action behavior.
	// Specific behavior belongs in a child class or Blueprint override.
}

bool AInteractableBase::TryAttachHeldItemToReceiver(
	const FInteractionContext& Context)
{
	if (!bAttachHeldItemToReceiverHoldPoint || !IsValid(Context.HeldItem))
	{
		return false;
	}

	if (ReceiverHoldPoints.IsEmpty())
	{
		UE_LOG(LogLibraryInteraction, Warning,
			TEXT("%s is configured to attach held items but has no receiver hold points."),
			*GetNameSafe(this));
		return false;
	}

	const APawn* InstigatorActor = Context.Instigator;
	if (!IsValid(InstigatorActor))
	{
		return false;
	}

	const FVector ViewLocation = InstigatorActor->GetPawnViewLocation();
	const FVector ViewDirection =
		InstigatorActor->GetBaseAimRotation().Vector().GetSafeNormal();
	const float AimRadiusSquared =
		FMath::Square(ReceiverHoldPointAimRadius);

	USceneComponent* BestHoldPoint = nullptr;
	float BestAimDistanceSquared = AimRadiusSquared;
	for (USceneComponent* HoldPoint : ReceiverHoldPoints)
	{
		if (!IsValid(HoldPoint))
		{
			continue;
		}

		const FVector PointLocation = HoldPoint->GetComponentLocation();
		const float DistanceAlongAim = FVector::DotProduct(
			PointLocation - ViewLocation,
			ViewDirection);
		if (DistanceAlongAim < 0.0f)
		{
			continue;
		}

		const FVector ClosestAimPoint =
			ViewLocation + ViewDirection * DistanceAlongAim;
		const float AimDistanceSquared =
			FVector::DistSquared(PointLocation, ClosestAimPoint);
		if (AimDistanceSquared <= BestAimDistanceSquared)
		{
			BestAimDistanceSquared = AimDistanceSquared;
			BestHoldPoint = HoldPoint;
		}
	}

	if (!IsValid(BestHoldPoint))
	{
		return false;
	}

	return Context.HeldItem->AttachToReceiverPoint(
		BestHoldPoint,
		ReceiverHoldPointLocationOffset,
		ReceiverHoldPointRotationOffset,
		this);
}
