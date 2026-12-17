// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LibInventoryComponent.generated.h"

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

    UFUNCTION(BlueprintPure, Category = "Inventory")
    ULibInventoryContainer* GetContainer() const { return Container; }

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryDefaultsDataAsset> DefaultInventory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryContainer> Container;
};