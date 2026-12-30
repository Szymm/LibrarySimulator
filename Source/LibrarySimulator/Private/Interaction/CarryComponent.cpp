// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/CarryComponent.h"

#include "GameFramework/Pawn.h"
#include "Interaction/InteractionComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"


UCarryComponent::UCarryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UCarryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// A disconnected pawn must not leave a pickup following a destroyed hold point.
	if (GetOwner() && GetOwner()->HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		if (APickableItemBase* Pickup = Cast<APickableItemBase>(HeldItem))
			Pickup->DropFromHands();
	}
	Super::EndPlay(EndPlayReason);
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

	// BeginCarry finishes setting the pickup's owner and carry target after
	// TrySetHeldItem returns. Querying the preview before then can fail.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				NotifyInteractionStateChanged();
			}));
	}
	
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
