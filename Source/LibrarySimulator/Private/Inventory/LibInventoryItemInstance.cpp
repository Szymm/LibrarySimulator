// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryItemInstance.h"
#include "Inventory/LibInventoryItemDefinition.h"

void ULibInventoryItemInstance::Initialize(
    ULibInventoryItemDefinition* InDefinition)
{
    Definition = InDefinition;

    if (!InstanceId.IsValid())
    {
        InstanceId = FGuid::NewGuid();
    }
}