// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"
#include "LibInventoryContainer.generated.h"

class ULibInventoryItemInstance;

USTRUCT(BlueprintType)
struct FLibInventoryStack
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULibInventoryItemInstance> Item = nullptr;

	UPROPERTY(BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 Count = 1;
};

USTRUCT(BlueprintType)
struct FLibInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FLibInventorySlotSetup Setup;

	UPROPERTY(BlueprintReadOnly)
	TArray<FLibInventoryStack> Stacks;
};

UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API ULibInventoryContainer : public UObject
{
	GENERATED_BODY()

public:
	bool InitializeFromDefaults(
		const ULibInventoryDefaultsDataAsset* Defaults,
		FText& OutFailureReason);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	const TArray<FLibInventorySlot>& GetSlots() const { return Slots; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool TryAddItem(
		ULibInventoryItemInstance* Item,
		int32 Count,
		EInventorySlot Slot,
		FText& OutFailureReason);

private:
	UPROPERTY()
	TArray<FLibInventorySlot> Slots;

	FLibInventorySlot* FindSlot(EInventorySlot Slot);
	const FLibInventorySlot* FindSlot(EInventorySlot Slot) const;

	bool CanAddDefinition(
		const ULibInventoryItemDefinition* Definition,
		int32 Count,
		EInventorySlot Slot,
		FText& OutFailureReason) const;
};