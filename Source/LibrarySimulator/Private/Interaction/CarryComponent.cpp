// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/CarryComponent.h"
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
	return true;
}

void UCarryComponent::ClearHeldItem(AActor* Item)
{
	if (GetOwner()
		&& GetOwner()->HasAuthority()
		&& HeldItem == Item)
	{
		HeldItem = nullptr;
	}
}

void UCarryComponent::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCarryComponent, HeldItem);
}
