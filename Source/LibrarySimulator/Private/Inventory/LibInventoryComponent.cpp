// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryContainer.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Logging/LibraryLogCategories.h"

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
	
	bool bResult = Container->InitializeFromDefaults(
		DefaultInventory,
		OutFailureReason);
	
	if (bResult)
	{
		UE_LOG(
			LogLibraryInventory,
			Log,
			TEXT("%s initialized its inventory from %s."),
			*GetNameSafe(GetOwner()),
			*GetNameSafe(DefaultInventory)
		);
	}
	else
	{
		UE_LOG(
			LogLibraryInventory,
			Warning,
			TEXT("%s failed to initialized its inventory from %s. Reason: %s"),
			*GetNameSafe(GetOwner()),
			*GetNameSafe(DefaultInventory),
			*OutFailureReason.ToString()
		);
	}
	
	return bResult;
}

bool ULibInventoryComponent::TryAddItem(
    ULibInventoryItemDefinition* Definition,
    EInventorySlot Slot,
    int32& OutCellIndex,
    FText& OutFailureReason)
{
    OutCellIndex = INDEX_NONE;

    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not add item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add an item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add item %s to slot %s: inventory container is not initialized."),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition),
            *UEnum::GetValueAsString(Slot)
        );

        return false;
    }

    if (!IsValid(Definition))
    {
        OutFailureReason = FText::FromString(
            TEXT("Item definition is invalid.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add item to slot %s: item definition is invalid."),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot)
        );

        return false;
    }

    ULibInventoryItemInstance* NewItem =
        NewObject<ULibInventoryItemInstance>(Container);

    if (!IsValid(NewItem))
    {
        OutFailureReason = FText::FromString(
            TEXT("Could not create an inventory item instance.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("%s could not create an item instance for definition %s."),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition)
        );

        return false;
    }

    NewItem->Initialize(Definition);

    if (!Container->TryAddItem(
            NewItem,
            Slot,
            OutCellIndex,
            OutFailureReason))
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to add item %s to slot %s. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition),
            *UEnum::GetValueAsString(Slot),
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s added item %s to slot %s, cell %d."),
        *GetNameSafe(GetOwner()),
        *GetNameSafe(Definition),
        *UEnum::GetValueAsString(Slot),
        OutCellIndex
    );

    return true;
}

bool ULibInventoryComponent::TryRemoveItem(
    EInventorySlot Slot,
    int32 CellIndex,
    ULibInventoryItemInstance*& OutRemovedItem,
    FText& OutFailureReason)
{
    OutRemovedItem = nullptr;

    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not remove item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not remove an item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not remove item from slot %s, cell %d: inventory container is not initialized."),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot),
            CellIndex
        );

        return false;
    }

    const bool bRemoved = Container->TryRemoveItem(
        Slot,
        CellIndex,
        OutRemovedItem,
        OutFailureReason
    );

    if (!bRemoved)
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to remove item from slot %s, cell %d. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot),
            CellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s removed item %s from slot %s, cell %d."),
        *GetNameSafe(GetOwner()),
        *GetNameSafe(OutRemovedItem),
        *UEnum::GetValueAsString(Slot),
        CellIndex
    );

    return true;
}

bool ULibInventoryComponent::TryMoveItem(
    EInventorySlot FromSlot,
    int32 FromCellIndex,
    EInventorySlot ToSlot,
    int32 ToCellIndex,
    FText& OutFailureReason)
{
    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not move inventory item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not move an inventory item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not move an inventory item: inventory container is not initialized."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    const bool bMoved = Container->TryMoveItem(
        FromSlot,
        FromCellIndex,
        ToSlot,
        ToCellIndex,
        OutFailureReason
    );

    if (!bMoved)
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to move item from %s cell %d to %s cell %d. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *UEnum::GetValueAsString(ToSlot),
            ToCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s moved item from %s cell %d to %s cell %d."),
        *GetNameSafe(GetOwner()),
        *UEnum::GetValueAsString(FromSlot),
        FromCellIndex,
        *UEnum::GetValueAsString(ToSlot),
        ToCellIndex
    );

    return true;
}
