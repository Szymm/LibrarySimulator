// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryItemActor.h"
#include "Inventory/LibInventoryItemInstance.h"

void ALibInventoryItemActor::InitializeFromItem(
	ULibInventoryItemInstance* InItem)
{
	ItemInstance = InItem;
}