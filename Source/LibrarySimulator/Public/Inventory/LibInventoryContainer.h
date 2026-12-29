// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"
#include "LibInventoryContainer.generated.h"

class ULibInventoryItemInstance;
class ULibInventoryItemDefinition;
struct FLibRepInventorySlot;


USTRUCT(BlueprintType)
struct FLibInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FLibInventorySlotSetup Setup;

	/** One cell holds at most one inventory item. */
	UPROPERTY(BlueprintReadOnly)
	TArray<TObjectPtr<ULibInventoryItemInstance>> Cells;
};

UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API ULibInventoryContainer : public UObject
{
	GENERATED_BODY()

public:
	// Presentation copies are local to the client and never used for server mutations.
	void BuildReplica(const TArray<FLibRepInventorySlot>& RepSlots);
	void MakeSnapshot(TArray<FLibRepInventorySlot>& OutSlots) const;
	bool InitializeFromDefaults(
		const ULibInventoryDefaultsDataAsset* Defaults,
		FText& OutFailureReason);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	const TArray<FLibInventorySlot>& GetSlots() const { return Slots; }

	bool TryAddItem(
		ULibInventoryItemInstance* Item,
		EInventorySlot Slot,
		int32& OutCellIndex,
		FText& OutFailureReason
	);

	bool CanStoreDefinitionInCell(
		const ULibInventoryItemDefinition* Definition,
		EInventorySlot Slot,
		int32 CellIndex,
		FText& OutFailureReason
	) const;

	bool TryAddItemToCell(
		ULibInventoryItemInstance* Item,
		EInventorySlot Slot,
		int32 CellIndex,
		FText& OutFailureReason
	);
	
	bool TryRemoveItem(
		EInventorySlot Slot,
		int32 CellIndex,
		ULibInventoryItemInstance*& OutRemovedItem,
		FText& OutFailureReason
	);
	
	bool TryMoveItem(
		EInventorySlot FromSlot,
		int32 FromCellIndex,
		EInventorySlot ToSlot,
		int32 ToCellIndex,
		FText& OutFailureReason
	);

	bool CanMoveItemToCell(
		EInventorySlot FromSlot,
		int32 FromCellIndex,
		EInventorySlot ToSlot,
		int32 ToCellIndex,
		FText& OutFailureReason
	) const;

private:
	UPROPERTY()
	TArray<FLibInventorySlot> Slots;

	FLibInventorySlot* FindSlot(EInventorySlot Slot);
	const FLibInventorySlot* FindSlot(EInventorySlot Slot) const;
};
