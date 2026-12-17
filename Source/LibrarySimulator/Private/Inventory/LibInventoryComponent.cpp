// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryContainer.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"

ULibInventoryComponent::ULibInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

bool ULibInventoryComponent::InitializeInventory(
	FText& OutFailureReason)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		OutFailureReason = FText::FromString(
			TEXT("Inventory initialization must run on the server."));
		return false;
	}

	if (!IsValid(DefaultInventory))
	{
		OutFailureReason = FText::FromString(
			TEXT("Default inventory asset is not assigned."));
		return false;
	}

	Container = NewObject<ULibInventoryContainer>(this);

	return Container->InitializeFromDefaults(
		DefaultInventory,
		OutFailureReason);
}