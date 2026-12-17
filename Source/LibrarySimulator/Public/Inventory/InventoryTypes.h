// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InventoryTypes.generated.h"

UENUM(BlueprintType)
enum class EInventorySlot : uint8
{
    None = 0,
    LeftPocket,
    RightPocket,
    ShirtPocket,
    Storage
};