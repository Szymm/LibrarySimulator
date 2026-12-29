// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "InventoryItemVariantData.generated.h"

class UTexture2D;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FLibInventoryItemVariantData : public FTableRowBase
{
	GENERATED_BODY()

	/** Name displayed for this specific item, such as a book title. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	/** Can be an author for a book or maker for another item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Creator;

	/** Optional mesh for this specific item's world appearance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TObjectPtr<UStaticMesh> WorldMesh = nullptr;

	/**
	 * Tags for this specific variant.
	 * Example: KeyId.ArchiveDoor or BookGenre.History.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FGameplayTagContainer VariantTags;

	/** Number of horizontal shelf units occupied by this book variant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (ClampMin = "1"))
	int32 BookWidthUnits = 1;
};
