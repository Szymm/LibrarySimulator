// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InventoryTypes.h"
#include "Components/ActorComponent.h"
#include "LibInventoryComponent.generated.h"

class ULibInventoryItemDefinition;
class ULibInventoryItemInstance;
class ULibInventoryContainer;
class ULibInventoryDefaultsDataAsset;

UCLASS(ClassGroup=(Inventory), meta=(BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API ULibInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    ULibInventoryComponent();

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool InitializeInventory(FText& OutFailureReason);
    
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryAddItem(
        ULibInventoryItemDefinition* Definition,
        EInventorySlot Slot,
        int32& OutCellIndex,
        FText& OutFailureReason
    );

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryRemoveItem(
        EInventorySlot Slot,
        int32 CellIndex,
        ULibInventoryItemInstance*& OutRemovedItem,
        FText& OutFailureReason
    );
    
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryMoveItem(
        EInventorySlot FromSlot,
        int32 FromCellIndex,
        EInventorySlot ToSlot,
        int32 ToCellIndex,
        FText& OutFailureReason
    );

    UFUNCTION(BlueprintPure, Category = "Inventory")
    ULibInventoryContainer* GetContainer() const { return Container; }

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryDefaultsDataAsset> DefaultInventory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryContainer> Container;
};