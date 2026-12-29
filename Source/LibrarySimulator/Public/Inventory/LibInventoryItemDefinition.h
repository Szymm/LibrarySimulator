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
	/** Broad category tag, such as Item.Book or Item.Key. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FGameplayTag ItemTag;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** Catalog containing the specific variants for this item category. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Variants")
	TObjectPtr<UDataTable> VariantDataTable = nullptr;

	/** Physical representation spawned when taken out of a container. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	TSoftClassPtr<AActor> WorldActorClass;

	/** Whether this item can also be transferred into an inventory container. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Handling")
	bool bCanBeStoredInInventory = false;

	/** Empty means the item can be stored in any slot.  */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TArray<EInventorySlot> AllowedSlots;
};
