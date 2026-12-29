// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Inventory/InventoryItemVariantData.h"
#include "LibInventoryItemInstance.generated.h"

class ULibInventoryItemDefinition;

UCLASS(BlueprintType, Blueprintable)
class LIBRARYSIMULATOR_API ULibInventoryItemInstance : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(
		ULibInventoryItemDefinition* InDefinition,
		FName InVariantId = NAME_None
	);

	// Creates a local, read-only presentation copy of a server item.
	void InitializeReplica(ULibInventoryItemDefinition* InDefinition,
		FName InVariantId, const FGuid& InInstanceId);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	ULibInventoryItemDefinition* GetDefinition() const
	{
		return Definition;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory")
	FGuid GetInstanceId() const
	{
		return InstanceId;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory")
	FName GetVariantId() const
	{
		return VariantId;
	}

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool GetVariantData(FLibInventoryItemVariantData& OutVariantData) const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<ULibInventoryItemDefinition> Definition = nullptr;

	/** Row name in Definition's VariantDataTable. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName VariantId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	FGuid InstanceId;
};
