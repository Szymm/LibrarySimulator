// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/InventoryTypes.h"
#include "LibInventoryDefaultsDataAsset.generated.h"

class ULibInventoryItemDefinition;

USTRUCT(BlueprintType)
struct FLibInventoryEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<ULibInventoryItemDefinition> ItemDefinition = nullptr;

    /** Row name in ItemDefinition's VariantDataTable. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName ItemVariantId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EInventorySlot Slot = EInventorySlot::None;
};

USTRUCT(BlueprintType)
struct FLibInventorySlotSetup
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EInventorySlot Slot = EInventorySlot::None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
    int32 CapacityUnits = 0;
};

UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API ULibInventoryDefaultsDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
    TArray<FLibInventorySlotSetup> Slots;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
    TArray<FLibInventoryEntry> StartingItems;
};
