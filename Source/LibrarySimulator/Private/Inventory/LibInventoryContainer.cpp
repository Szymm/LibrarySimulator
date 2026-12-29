// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryContainer.h"

#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Inventory/LibInventoryReplication.h"
#include "Logging/LibraryLogCategories.h"

void ULibInventoryContainer::MakeSnapshot(TArray<FLibRepInventorySlot>& OutSlots) const
{
    OutSlots.Reset();
    for (const FLibInventorySlot& Slot : Slots)
    {
        FLibRepInventorySlot& RepSlot = OutSlots.AddDefaulted_GetRef();
        RepSlot.Setup = Slot.Setup;
        RepSlot.Cells.SetNum(Slot.Cells.Num());
        for (int32 Index = 0; Index < Slot.Cells.Num(); ++Index)
        {
            if (const ULibInventoryItemInstance* Item = Slot.Cells[Index])
            {
                RepSlot.Cells[Index].Definition = Item->GetDefinition();
                RepSlot.Cells[Index].VariantId = Item->GetVariantId();
                RepSlot.Cells[Index].InstanceId = Item->GetInstanceId();
            }
        }
    }
}

void ULibInventoryContainer::BuildReplica(const TArray<FLibRepInventorySlot>& RepSlots)
{
    Slots.Reset();
    for (const FLibRepInventorySlot& RepSlot : RepSlots)
    {
        FLibInventorySlot& Slot = Slots.AddDefaulted_GetRef();
        Slot.Setup = RepSlot.Setup;
        Slot.Cells.SetNum(RepSlot.Cells.Num());
        for (int32 Index = 0; Index < RepSlot.Cells.Num(); ++Index)
        {
            const FLibRepInventoryCell& Cell = RepSlot.Cells[Index];
            if (Cell.Definition && Cell.InstanceId.IsValid())
            {
                ULibInventoryItemInstance* Item = NewObject<ULibInventoryItemInstance>(this);
                Item->InitializeReplica(Cell.Definition, Cell.VariantId, Cell.InstanceId);
                Slot.Cells[Index] = Item;
            }
        }
    }
}

bool ULibInventoryContainer::InitializeFromDefaults(
    const ULibInventoryDefaultsDataAsset* Defaults,
    FText& OutFailureReason)
{
    Slots.Reset();

    if (!IsValid(Defaults))
    {
        OutFailureReason =
            FText::FromString(TEXT("Defaults asset is missing."));
        return false;
    }

    for (const FLibInventorySlotSetup& Setup : Defaults->Slots)
    {
        if (Setup.Slot == EInventorySlot::None
            || Setup.CapacityUnits < 0
            || FindSlot(Setup.Slot))
        {
            OutFailureReason = FText::FromString(
                TEXT("A pocket setup is invalid or duplicated.")
            );
            Slots.Reset();
            return false;
        }

        FLibInventorySlot NewSlot;
        NewSlot.Setup = Setup;
        NewSlot.Cells.SetNum(Setup.CapacityUnits);
        Slots.Add(NewSlot);
    }

    for (const FLibInventoryEntry& Entry : Defaults->StartingItems)
    {
        if (!IsValid(Entry.ItemDefinition))
        {
            OutFailureReason = FText::FromString(
                TEXT("A starting inventory entry has no item definition.")
            );
            Slots.Reset();
            return false;
        }

        ULibInventoryItemInstance* Instance =
            NewObject<ULibInventoryItemInstance>(this);

        Instance->Initialize(Entry.ItemDefinition, Entry.ItemVariantId);

        int32 AddedCellIndex = INDEX_NONE;
        bool bAdded = TryAddItem(
                Instance,
                Entry.Slot,
                AddedCellIndex,
                OutFailureReason);
	
        if (bAdded)
        {
            UE_LOG(
                LogLibraryInventory,
                Log,
                TEXT("%s added %s (variant '%s') to %s slot."),
                *GetName(),
                *Instance->GetName(),
                *Entry.ItemVariantId.ToString(),
                *UEnum::GetValueAsString(Entry.Slot)
            );
        }
        else
        {
            UE_LOG(
                LogLibraryInventory,
                Warning,
                TEXT("%s failed to add %s (variant '%s') to %s slot. Reason: %s"),
                *GetName(),
                *Instance->GetName(),
                *Entry.ItemVariantId.ToString(),
                *UEnum::GetValueAsString(Entry.Slot),
                *OutFailureReason.ToString()
            );
            
            Slots.Reset();
            return false;
        }
    }

    OutFailureReason = FText::GetEmpty();
    return true;
}

FLibInventorySlot* ULibInventoryContainer::FindSlot(EInventorySlot Slot)
{
    return Slots.FindByPredicate(
        [Slot](const FLibInventorySlot& Entry)
        {
            return Entry.Setup.Slot == Slot;
        }
    );
}

const FLibInventorySlot* ULibInventoryContainer::FindSlot(
    EInventorySlot Slot) const
{
    return Slots.FindByPredicate(
        [Slot](const FLibInventorySlot& Entry)
        {
            return Entry.Setup.Slot == Slot;
        }
    );
}

bool ULibInventoryContainer::TryAddItem(
    ULibInventoryItemInstance* Item,
    EInventorySlot Slot,
    int32& OutCellIndex,
    FText& OutFailureReason)
{
    OutCellIndex = INDEX_NONE;

    if (!IsValid(Item) || !IsValid(Item->GetDefinition()))
    {
        OutFailureReason =
            FText::FromString(TEXT("Invalid inventory item."));
        return false;
    }

    const ULibInventoryItemDefinition* Definition = Item->GetDefinition();

    if (!Definition->bCanBeStoredInInventory)
    {
        OutFailureReason =
            FText::FromString(TEXT("This item cannot be stored."));
        return false;
    }

    if (!Definition->AllowedSlots.IsEmpty()
        && !Definition->AllowedSlots.Contains(Slot))
    {
        OutFailureReason =
            FText::FromString(TEXT("This item is not allowed in that pocket."));
        return false;
    }

    FLibInventorySlot* TargetSlot = FindSlot(Slot);
    if (!TargetSlot)
    {
        OutFailureReason =
            FText::FromString(TEXT("That pocket is not configured."));
        return false;
    }

    for (const FLibInventorySlot& ExistingSlot : Slots)
    {
        for (const TObjectPtr<ULibInventoryItemInstance>& ExistingItem
            : ExistingSlot.Cells)
        {
            if (IsValid(ExistingItem)
                && ExistingItem->GetInstanceId() == Item->GetInstanceId())
            {
                OutFailureReason =
                    FText::FromString(TEXT("This item is already stored."));
                return false;
            }
        }
    }

    const int32 FreeCellIndex = TargetSlot->Cells.IndexOfByPredicate(
        [](const TObjectPtr<ULibInventoryItemInstance>& Cell)
        {
            return !IsValid(Cell);
        }
    );

    if (FreeCellIndex == INDEX_NONE)
    {
        OutFailureReason =
            FText::FromString(TEXT("That pocket is full."));
        return false;
    }

    TargetSlot->Cells[FreeCellIndex] = Item;
    OutCellIndex = FreeCellIndex;
    OutFailureReason = FText::GetEmpty();
    return true;
}

bool ULibInventoryContainer::CanStoreDefinitionInCell(
	const ULibInventoryItemDefinition* Definition,
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason) const
{
	if (!IsValid(Definition))
	{
		OutFailureReason = FText::FromString(TEXT("Invalid item definition."));
		return false;
	}

	if (!Definition->bCanBeStoredInInventory)
	{
		OutFailureReason = FText::FromString(TEXT("Cannot store this item."));
		return false;
	}

	if (!Definition->AllowedSlots.IsEmpty()
		&& !Definition->AllowedSlots.Contains(Slot))
	{
		OutFailureReason = FText::FromString(TEXT("Wrong slot."));
		return false;
	}

	const FLibInventorySlot* TargetSlot = FindSlot(Slot);
	if (!TargetSlot)
	{
		OutFailureReason = FText::FromString(TEXT("This slot is not configured."));
		return false;
	}

	if (!TargetSlot->Cells.IsValidIndex(CellIndex))
	{
		OutFailureReason = FText::FromString(TEXT("This cell does not exist."));
		return false;
	}

	if (IsValid(TargetSlot->Cells[CellIndex]))
	{
		OutFailureReason = FText::FromString(TEXT("This cell is occupied."));
		return false;
	}

	OutFailureReason = FText::GetEmpty();
	return true;
}

bool ULibInventoryContainer::TryAddItemToCell(
	ULibInventoryItemInstance* Item,
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason)
{
	if (!IsValid(Item) || !IsValid(Item->GetDefinition()))
	{
		OutFailureReason = FText::FromString(TEXT("Invalid inventory item."));
		return false;
	}

	if (!CanStoreDefinitionInCell(
		Item->GetDefinition(),
		Slot,
		CellIndex,
		OutFailureReason))
	{
		return false;
	}

	for (const FLibInventorySlot& ExistingSlot : Slots)
	{
		for (const TObjectPtr<ULibInventoryItemInstance>& ExistingItem
			: ExistingSlot.Cells)
		{
			if (IsValid(ExistingItem)
				&& ExistingItem->GetInstanceId() == Item->GetInstanceId())
			{
				OutFailureReason = FText::FromString(
					TEXT("This item is already stored."));
				return false;
			}
		}
	}

	FLibInventorySlot* TargetSlot = FindSlot(Slot);
	check(TargetSlot);
	TargetSlot->Cells[CellIndex] = Item;
	OutFailureReason = FText::GetEmpty();

	UE_LOG(LogLibraryInventory, Log,
		TEXT("Added item %s to slot %s, cell %d."),
		*GetNameSafe(Item),
		*UEnum::GetValueAsString(Slot),
		CellIndex);
	return true;
}

bool ULibInventoryContainer::TryRemoveItem(
    EInventorySlot Slot,
    int32 CellIndex,
    ULibInventoryItemInstance*& OutRemovedItem,
    FText& OutFailureReason)
{
    OutRemovedItem = nullptr;

    FLibInventorySlot* TargetSlot = FindSlot(Slot);
    if (!TargetSlot)
    {
        OutFailureReason = FText::FromString(
            TEXT("That pocket is not configured.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not remove item from slot %s, cell %d: slot is not configured. Reason: %s"),
            *UEnum::GetValueAsString(Slot),
            CellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    if (!TargetSlot->Cells.IsValidIndex(CellIndex))
    {
        OutFailureReason = FText::FromString(
            TEXT("That inventory cell does not exist.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not remove item from slot %s, cell %d: cell index is invalid. Reason: %s"),
            *UEnum::GetValueAsString(Slot),
            CellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    ULibInventoryItemInstance* Item =
        TargetSlot->Cells[CellIndex];

    if (!IsValid(Item))
    {
        OutFailureReason = FText::FromString(
            TEXT("That inventory cell is empty.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not remove item from slot %s, cell %d: cell is empty. Reason: %s"),
            *UEnum::GetValueAsString(Slot),
            CellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    OutRemovedItem = Item;
    TargetSlot->Cells[CellIndex] = nullptr;
    OutFailureReason = FText::GetEmpty();

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("Removed item %s, instance ID %s, from slot %s, cell %d."),
        *GetNameSafe(Item),
        *Item->GetInstanceId().ToString(),
        *UEnum::GetValueAsString(Slot),
        CellIndex
    );

    return true;
}

bool ULibInventoryContainer::TryMoveItem(
    EInventorySlot FromSlot,
    int32 FromCellIndex,
    EInventorySlot ToSlot,
    int32 ToCellIndex,
    FText& OutFailureReason)
{
    FLibInventorySlot* SourceSlot = FindSlot(FromSlot);
    if (!SourceSlot)
    {
        OutFailureReason = FText::FromString(
            TEXT("The source pocket is not configured.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item from slot %s, cell %d: source pocket is not configured. Reason: %s"),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    FLibInventorySlot* DestinationSlot = FindSlot(ToSlot);
    if (!DestinationSlot)
    {
        OutFailureReason = FText::FromString(
            TEXT("The destination pocket is not configured.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item to slot %s, cell %d: destination pocket is not configured. Reason: %s"),
            *UEnum::GetValueAsString(ToSlot),
            ToCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    if (!SourceSlot->Cells.IsValidIndex(FromCellIndex))
    {
        OutFailureReason = FText::FromString(
            TEXT("The source cell does not exist.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item from slot %s, cell %d: source cell index is invalid. Reason: %s"),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    if (!DestinationSlot->Cells.IsValidIndex(ToCellIndex))
    {
        OutFailureReason = FText::FromString(
            TEXT("The destination cell does not exist.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item to slot %s, cell %d: destination cell index is invalid. Reason: %s"),
            *UEnum::GetValueAsString(ToSlot),
            ToCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    ULibInventoryItemInstance* Item =
        SourceSlot->Cells[FromCellIndex];

    if (!IsValid(Item))
    {
        OutFailureReason = FText::FromString(
            TEXT("The source cell is empty.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item from slot %s, cell %d: source cell is empty. Reason: %s"),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    if (SourceSlot == DestinationSlot
        && FromCellIndex == ToCellIndex)
    {
        OutFailureReason = FText::GetEmpty();

        UE_LOG(
            LogLibraryInventory,
            Log,
            TEXT("Move ignored: item %s is already in slot %s, cell %d."),
            *GetNameSafe(Item),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex
        );

        return true;
    }

    if (IsValid(DestinationSlot->Cells[ToCellIndex]))
    {
        OutFailureReason = FText::FromString(
            TEXT("The destination cell is occupied.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item %s from %s cell %d to %s cell %d: destination cell is occupied. Reason: %s"),
            *GetNameSafe(Item),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *UEnum::GetValueAsString(ToSlot),
            ToCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    const ULibInventoryItemDefinition* Definition =
        Item->GetDefinition();

    if (!IsValid(Definition))
    {
        OutFailureReason = FText::FromString(
            TEXT("The item has no valid definition.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item %s: its item definition is invalid."),
            *GetNameSafe(Item)
        );

        return false;
    }

    if (!Definition->bCanBeStoredInInventory)
    {
        OutFailureReason = FText::FromString(
            TEXT("This item cannot be stored in inventory.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item %s to slot %s: its definition disallows inventory storage."),
            *GetNameSafe(Item),
            *UEnum::GetValueAsString(ToSlot)
        );

        return false;
    }

    if (!Definition->AllowedSlots.IsEmpty()
        && !Definition->AllowedSlots.Contains(ToSlot))
    {
        OutFailureReason = FText::FromString(
            TEXT("This item is not allowed in the destination pocket.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Could not move item %s from %s to %s: destination slot is not allowed by its definition."),
            *GetNameSafe(Item),
            *UEnum::GetValueAsString(FromSlot),
            *UEnum::GetValueAsString(ToSlot)
        );

        return false;
    }

    DestinationSlot->Cells[ToCellIndex] = Item;
    SourceSlot->Cells[FromCellIndex] = nullptr;
    OutFailureReason = FText::GetEmpty();

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("Moved item %s from slot %s, cell %d to slot %s, cell %d."),
        *GetNameSafe(Item),
        *UEnum::GetValueAsString(FromSlot),
        FromCellIndex,
        *UEnum::GetValueAsString(ToSlot),
        ToCellIndex
    );

    return true;
}

bool ULibInventoryContainer::CanMoveItemToCell(
	EInventorySlot FromSlot,
	int32 FromCellIndex,
	EInventorySlot ToSlot,
	int32 ToCellIndex,
	FText& OutFailureReason) const
{
	const FLibInventorySlot* SourceSlot = FindSlot(FromSlot);
	const FLibInventorySlot* DestinationSlot = FindSlot(ToSlot);
	if (!SourceSlot || !DestinationSlot)
	{
		OutFailureReason = FText::FromString(TEXT("Slot is not configured."));
		return false;
	}
	if (!SourceSlot->Cells.IsValidIndex(FromCellIndex)
		|| !DestinationSlot->Cells.IsValidIndex(ToCellIndex))
	{
		OutFailureReason = FText::FromString(TEXT("Inventory cell does not exist."));
		return false;
	}

	const ULibInventoryItemInstance* Item = SourceSlot->Cells[FromCellIndex];
	if (!IsValid(Item) || !IsValid(Item->GetDefinition()))
	{
		OutFailureReason = FText::FromString(TEXT("Source cell has no valid item."));
		return false;
	}
	if (SourceSlot == DestinationSlot && FromCellIndex == ToCellIndex)
	{
		OutFailureReason = FText::GetEmpty();
		return true;
	}
	const ULibInventoryItemDefinition* Definition = Item->GetDefinition();
	if (!Definition->bCanBeStoredInInventory)
	{
		OutFailureReason = FText::FromString(TEXT("This item cannot be stored in inventory."));
		return false;
	}
	if (!Definition->AllowedSlots.IsEmpty()
		&& !Definition->AllowedSlots.Contains(ToSlot))
	{
		OutFailureReason = FText::FromString(TEXT("Wrong slot."));
		return false;
	}
	if (IsValid(DestinationSlot->Cells[ToCellIndex]))
	{
		OutFailureReason = FText::FromString(TEXT("This cell is occupied."));
		return false;
	}

	OutFailureReason = FText::GetEmpty();
	return true;
}
