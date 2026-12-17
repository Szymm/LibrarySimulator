// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractableBase.h"

#include "Character/PlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "Interaction/LibInteractionCollisionComponent.h"

AInteractableBase::AInteractableBase()
{
	PrimaryActorTick.bCanEverTick = false;

	Cube = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cube"));
	SetRootComponent(Cube);
	Cube->SetRelativeScale3D(FVector(0.3f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMesh.Succeeded())
	{
		Cube->SetStaticMesh(CubeMesh.Object);
	}

	// Physical collision used when sweeping the held item.
	Cube->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Cube->SetCollisionObjectType(ECC_WorldDynamic);
	Cube->SetCollisionResponseToAllChannels(ECR_Block);
	Cube->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Cube->SetSimulatePhysics(false);

	LibInteractionBox =
		CreateDefaultSubobject<ULibInteractionBoxComponent>(
			TEXT("LibInteractionBox")
		);
	LibInteractionBox->SetupAttachment(Cube);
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