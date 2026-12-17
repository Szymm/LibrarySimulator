// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LibInventoryFunctionLibrary.generated.h"

class ULibInventoryComponent;
class ULibInventoryItemDefinition;

UCLASS()
class LIBRARYSIMULATOR_API ULibInventoryFunctionLibrary
	: public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory|Debug")
	static bool DebugTryAddItem(
		ULibInventoryComponent* Inventory,
		ULibInventoryItemDefinition* Definition,
		int32 Count,
		EInventorySlot Slot,
		FText& OutResult);
};