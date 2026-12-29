// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryItemInstance.h"

#include "Engine/DataTable.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Logging/LibraryLogCategories.h"

void ULibInventoryItemInstance::InitializeReplica(
    ULibInventoryItemDefinition* InDefinition, FName InVariantId,
    const FGuid& InInstanceId)
{
    Definition = InDefinition;
    VariantId = InVariantId;
    InstanceId = InInstanceId;
}

void ULibInventoryItemInstance::Initialize(
    ULibInventoryItemDefinition* InDefinition,
    FName InVariantId)
{
    Definition = InDefinition;
    VariantId = InVariantId;

    if (!InstanceId.IsValid())
    {
        InstanceId = FGuid::NewGuid();
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("Initialized item instance %s with definition %s, variant '%s', instance ID %s."),
        *GetNameSafe(this),
        *GetNameSafe(Definition),
        *VariantId.ToString(),
        *InstanceId.ToString()
    );
}

bool ULibInventoryItemInstance::GetVariantData(
    FLibInventoryItemVariantData& OutVariantData) const
{
    OutVariantData = FLibInventoryItemVariantData();

    if (!IsValid(Definition))
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Cannot get variant data for item instance %s: definition is invalid."),
            *GetNameSafe(this)
        );
        return false;
    }

    UDataTable* VariantDataTable = Definition->VariantDataTable;
    if (!IsValid(VariantDataTable))
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Cannot get variant data for item instance %s, definition %s: variant Data Table is not assigned."),
            *GetNameSafe(this),
            *GetNameSafe(Definition)
        );
        return false;
    }

    if (VariantId.IsNone())
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Cannot get variant data for item instance %s, definition %s: VariantId is None."),
            *GetNameSafe(this),
            *GetNameSafe(Definition)
        );
        return false;
    }

    const FLibInventoryItemVariantData* FoundRow =
        VariantDataTable->FindRow<FLibInventoryItemVariantData>(
            VariantId,
            TEXT("ULibInventoryItemInstance::GetVariantData"),
            false
        );

    if (!FoundRow)
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("Cannot get variant data for item instance %s: row '%s' was not found in Data Table %s."),
            *GetNameSafe(this),
            *VariantId.ToString(),
            *GetNameSafe(VariantDataTable)
        );
        return false;
    }

    OutVariantData = *FoundRow;
    return true;
}
