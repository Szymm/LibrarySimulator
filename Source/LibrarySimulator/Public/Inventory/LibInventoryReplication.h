// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"
#include "LibInventoryReplication.generated.h"

USTRUCT(BlueprintType)
struct FLibRepInventoryCell
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULibInventoryItemDefinition> Definition = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FName VariantId = NAME_None;

	UPROPERTY(BlueprintReadOnly)
	FGuid InstanceId;
};

USTRUCT(BlueprintType)
struct FLibRepInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FLibInventorySlotSetup Setup;

	UPROPERTY(BlueprintReadOnly)
	TArray<FLibRepInventoryCell> Cells;
};
