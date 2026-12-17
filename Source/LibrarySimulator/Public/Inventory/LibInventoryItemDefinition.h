// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Inventory/InventoryTypes.h"
#include "LibInventoryItemDefinition.generated.h"

class AActor;
class UTexture2D;

UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API ULibInventoryItemDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FGameplayTag ItemTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** Physical representation spawned when taken out of a container. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	TSubclassOf<AActor> WorldActorClass;

	/** Whether this item can be carried as a physical object in the player's hand. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Handling")
	bool bCanBeHeld = true;

	/** Whether this item can also be transferred into an inventory container. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Handling")
	bool bCanBeStoredInInventory = false;

	/** 1 means nonstackable; larger values allow stacks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory",
		meta = (ClampMin = "1"))
	int32 MaxStackCount = 1;

	/** Capacity used by one stack, regardless of its item count. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory",
		meta = (ClampMin = "1"))
	int32 StackCapacityCost = 1;

	/** Empty means the item can be stored in any slot. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TArray<EInventorySlot> AllowedSlots;
};
