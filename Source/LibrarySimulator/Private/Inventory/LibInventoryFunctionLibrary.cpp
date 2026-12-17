// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryFunctionLibrary.h"
#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryItemDefinition.h"

bool ULibInventoryFunctionLibrary::DebugTryAddItem(
    ULibInventoryComponent* Inventory,
    ULibInventoryItemDefinition* Definition,
    int32 Count,
    EInventorySlot Slot,
    FText& OutResult)
{
    if (!IsValid(Inventory))
    {
        OutResult = FText::FromString(TEXT("Inventory component is missing."));
        return false;
    }

    // Route to the component's validated operation.
    // Add that operation before using this debug wrapper.
    OutResult = FText::FromString(
        TEXT("TryAddItem is not exposed by the current component yet."));
    return false;
}