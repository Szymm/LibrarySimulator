// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryContainer.h"

#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"

bool ULibInventoryContainer::InitializeFromDefaults(
    const ULibInventoryDefaultsDataAsset* Defaults,
    FText& OutFailureReason)
{
    Slots.Reset();

    if (!IsValid(Defaults))
    {
        OutFailureReason = FText::FromString(TEXT("Defaults asset is missing."));
        return false;
    }

    for (const FLibInventorySlotSetup& Setup : Defaults->Slots)
    {
        if (Setup.Slot == EInventorySlot::None)
        {
            OutFailureReason = FText::FromString(
                TEXT("A slot setup uses None."));
            return false;
        }

        FLibInventorySlot NewSlot;
        NewSlot.Setup = Setup;
        Slots.Add(NewSlot);
    }

    // Add each starting entry through normal validation.
    for (const FLibInventoryEntry& Entry : Defaults->StartingItems)
    {
        if (!IsValid(Entry.ItemDefinition) || Entry.Count <= 0)
        {
            OutFailureReason = FText::FromString(
                TEXT("A starting inventory entry is invalid."));
            Slots.Reset();
            return false;
        }

        ULibInventoryItemInstance* Instance =
            NewObject<ULibInventoryItemInstance>(this);

        Instance->Initialize(Entry.ItemDefinition);

        if (!TryAddItem(
                Instance,
                Entry.Count,
                Entry.Slot,
                OutFailureReason))
        {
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
        });
}

const FLibInventorySlot* ULibInventoryContainer::FindSlot(
    EInventorySlot Slot) const
{
    return Slots.FindByPredicate(
        [Slot](const FLibInventorySlot& Entry)
        {
            return Entry.Setup.Slot == Slot;
        });
}

bool ULibInventoryContainer::CanAddDefinition(
    const ULibInventoryItemDefinition* Definition,
    int32 Count,
    EInventorySlot Slot,
    FText& OutFailureReason) const
{
    if (!IsValid(Definition) || Count <= 0)
    {
        OutFailureReason = FText::FromString(TEXT("Invalid item or count."));
        return false;
    }

    const FLibInventorySlot* TargetSlot = FindSlot(Slot);
    if (!TargetSlot)
    {
        OutFailureReason = FText::FromString(TEXT("Slot is not configured."));
        return false;
    }

    if (!Definition->AllowedSlots.IsEmpty()
        && !Definition->AllowedSlots.Contains(Slot))
    {
        OutFailureReason = FText::FromString(
            TEXT("This item is not allowed in that slot."));
        return false;
    }

    const int32 MaxStack = FMath::Max(1, Definition->MaxStackCount);
    const int32 NewStackCount = FMath::DivideAndRoundUp(Count, MaxStack);

    int32 UsedCapacity = 0;
    for (const FLibInventoryStack& Stack : TargetSlot->Stacks)
    {
        if (IsValid(Stack.Item) && IsValid(Stack.Item->GetDefinition()))
        {
            UsedCapacity += Stack.Item->GetDefinition()->StackCapacityCost;
        }
    }

    const int32 NewCapacity =
        NewStackCount * Definition->StackCapacityCost;

    if (UsedCapacity + NewCapacity > TargetSlot->Setup.CapacityUnits)
    {
        OutFailureReason = FText::FromString(TEXT("Slot is full."));
        return false;
    }

    OutFailureReason = FText::GetEmpty();
    return true;
}

bool ULibInventoryContainer::TryAddItem(
    ULibInventoryItemInstance* Item,
    int32 Count,
    EInventorySlot Slot,
    FText& OutFailureReason)
{
    if (!IsValid(Item) || !IsValid(Item->GetDefinition()))
    {
        OutFailureReason = FText::FromString(TEXT("Invalid item instance."));
        return false;
    }

    ULibInventoryItemDefinition* Definition = Item->GetDefinition();

    if (!CanAddDefinition(Definition, Count, Slot, OutFailureReason))
    {
        return false;
    }

    FLibInventorySlot* TargetSlot = FindSlot(Slot);
    if (!TargetSlot)
    {
        OutFailureReason = FText::FromString(TEXT("Slot is not configured."));
        return false;
    }

    const int32 MaxStack = FMath::Max(1, Definition->MaxStackCount);
    int32 Remaining = Count;

    while (Remaining > 0)
    {
        const int32 ThisStackCount = FMath::Min(Remaining, MaxStack);

        FLibInventoryStack NewStack;
        NewStack.Item = Item;
        NewStack.Count = ThisStackCount;
        TargetSlot->Stacks.Add(NewStack);

        Remaining -= ThisStackCount;
    }

    OutFailureReason = FText::GetEmpty();
    return true;
}