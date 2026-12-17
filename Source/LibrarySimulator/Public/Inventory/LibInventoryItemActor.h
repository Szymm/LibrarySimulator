// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LibInventoryItemActor.generated.h"

class ULibInventoryItemInstance;

UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API ALibInventoryItemActor : public AActor
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void InitializeFromItem(ULibInventoryItemInstance* InItem);

    UFUNCTION(BlueprintPure, Category = "Inventory")
    ULibInventoryItemInstance* GetItemInstance() const { return ItemInstance; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryItemInstance> ItemInstance;
};