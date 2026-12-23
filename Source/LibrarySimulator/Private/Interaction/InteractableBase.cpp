// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractableBase.h"

#include "Character/PlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "Interaction/LibInteractionCollisionComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"
#include "Components/StaticMeshComponent.h"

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

UStaticMeshComponent* AInteractableBase::FindReceiverHoldSocketComponent() const
{
	if (!bCanReceiveHeldItems || ReceiverHoldSocketName.IsNone())
	{
		return nullptr;
	}

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents<UStaticMeshComponent>(MeshComponents);
	for (UStaticMeshComponent* MeshComponent : MeshComponents)
	{
		if (IsValid(MeshComponent)
			&& MeshComponent->DoesSocketExist(ReceiverHoldSocketName))
		{
			return MeshComponent;
		}
	}
	return nullptr;
}

bool AInteractableBase::SetHeldItemReceiverPreview(
	const FInteractionContext& Context) const
{
	UStaticMeshComponent* ReceiverMesh = FindReceiverHoldSocketComponent();
	if (!IsValid(Context.HeldItem) || !IsValid(ReceiverMesh))
	{
		return false;
	}

	return Context.HeldItem->BeginReceiverHoldPreview(
		ReceiverMesh,
		ReceiverHoldSocketName);
}
