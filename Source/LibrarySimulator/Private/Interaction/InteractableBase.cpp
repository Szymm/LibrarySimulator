// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractableBase.h"

#include "Character/PlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "Interaction/LibInteractionCollisionComponent.h"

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
