// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/CarryComponent.h"

#include "GameFramework/Pawn.h"
#include "Interaction/InteractionComponent.h"
#include "Logging/LibraryLogCategories.h"
#include "Net/UnrealNetwork.h"


UCarryComponent::UCarryComponent()
{
	SetIsReplicatedByDefault(true);
}

AActor* UCarryComponent::GetHeldItem() const
{
	return HeldItem;
}

bool UCarryComponent::TrySetHeldItem(AActor* NewItem)
{
	if (!GetOwner()
		|| !GetOwner()->HasAuthority()
		|| !IsValid(NewItem)
		|| IsValid(HeldItem))
	{
		return false;
	}

	HeldItem = NewItem;
	
	UE_LOG(
		LogLibraryInteraction,
		Log,
		TEXT("%s now holds %s."),
		*GetNameSafe(GetOwner()),
		*GetNameSafe(NewItem)
	);

	NotifyInteractionStateChanged();
	
	return true;
}

void UCarryComponent::ClearHeldItem(AActor* Item)
{
	if (GetOwner()
		&& GetOwner()->HasAuthority()
		&& HeldItem == Item)
	{
		HeldItem = nullptr;
		
		UE_LOG(
			LogLibraryInteraction,
			Log,
			TEXT("%s released held item %s."),
			*GetNameSafe(GetOwner()),
			*GetNameSafe(Item)
		);

		NotifyInteractionStateChanged();
	}
}

void UCarryComponent::OnRep_HeldItem()
{
	NotifyInteractionStateChanged();
}

void UCarryComponent::NotifyInteractionStateChanged() const
{
	const APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (!OwningPawn || !OwningPawn->IsLocallyControlled())
	{
		return;
	}

	if (UInteractionComponent* InteractionComponent =
		OwningPawn->FindComponentByClass<UInteractionComponent>())
	{
		InteractionComponent->RefreshInteraction();
	}
}

void UCarryComponent::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCarryComponent, HeldItem);
}
