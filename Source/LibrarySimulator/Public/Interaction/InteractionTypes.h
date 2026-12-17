// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InteractionTypes.generated.h"

UENUM(BlueprintType)
enum class ELibraryInteractionType : uint8
{
    None = 0,
    Use,
    Give,
    PickUp,
    Drop,
    Place,
    Talk
};