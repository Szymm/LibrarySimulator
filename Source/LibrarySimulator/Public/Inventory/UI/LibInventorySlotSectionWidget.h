// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/LibInventoryContainer.h"
#include "LibInventorySlotSectionWidget.generated.h"

class ULibInventoryCellWidget;
class UPanelWidget;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnInventorySectionCellEvent,
	ULibInventoryCellWidget*
);

/** Displays one configured pocket/storage section and its cells. */
UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API ULibInventorySlotSectionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void SetupSection(const FLibInventorySlot& SlotData);

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	EInventorySlot SlotType = EInventorySlot::None;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	FText SlotDisplayName;

	FOnInventorySectionCellEvent OnCellHovered;
	FOnInventorySectionCellEvent OnCellUnhovered;
	FOnInventorySectionCellEvent OnCellClicked;
	FOnInventorySectionCellEvent OnCellCreated;
	FOnInventorySectionCellEvent OnCellDragStarted;
	FOnInventorySectionCellEvent OnCellDragReleased;

protected:
	void HandleCellHovered(ULibInventoryCellWidget* CellWidget);
	void HandleCellUnhovered(ULibInventoryCellWidget* CellWidget);
	void HandleCellClicked(ULibInventoryCellWidget* CellWidget);
	void HandleCellDragStarted(ULibInventoryCellWidget* CellWidget);
	void HandleCellDragReleased(ULibInventoryCellWidget* CellWidget);

	/** Required panel named CellsPanel; use a Uniform Grid Panel in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CellsPanel;

	/** Optional title widget named SectionTitle. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SectionTitle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|UI")
	TSubclassOf<ULibInventoryCellWidget> CellWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|UI",
		meta = (ClampMin = "1"))
	int32 ColumnsPerRow = 4;
};
