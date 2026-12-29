// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LibInventoryScreenWidget.generated.h"

class ULibInventoryComponent;
class ULibInventoryCellWidget;
class ULibInventoryItemInstance;
class ULibInventorySlotSectionWidget;
class UButton;
class UImage;
class UPanelWidget;
class UTextBlock;
class APickableItemBase;
struct FGeometry;
struct FPointerEvent;
class FReply;

/** Root inventory UI. Builds one section per configured runtime inventory slot. */
UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API ULibInventoryScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	bool InitializeFromInventory(ULibInventoryComponent* InInventoryComponent);

	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	bool RebuildInventoryLayout();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void HandleHoldButtonClicked();

	UFUNCTION()
	void HandleDropButtonClicked();

	void HandleCellHovered(ULibInventoryCellWidget* CellWidget);
	void HandleCellUnhovered(ULibInventoryCellWidget* CellWidget);
	void HandleCellClicked(ULibInventoryCellWidget* CellWidget);
	void ClearSelection();
	void UpdateSelectionPresentation();
	FText GetItemDisplayName(ULibInventoryItemInstance* Item) const;
	APickableItemBase* GetCurrentlyHeldPickable() const;
	void RefreshCarryPreview();
	void UpdateCarryPreviewPosition();
	void UpdateCarryPlacementFeedback(ULibInventoryCellWidget* CellWidget);
	void HandleCellCreated(ULibInventoryCellWidget* CellWidget);
	void HandleInventoryViewChanged();
	void HandleInventoryDragStarted(ULibInventoryCellWidget* CellWidget);
	void HandleInventoryDragReleased(ULibInventoryCellWidget* CellWidget);
	ULibInventoryCellWidget* FindCellUnderCursor();
	void FinishInventoryDrag(bool bKeepFailureFeedback = false,
		const FText& FailureFeedback = FText::GetEmpty());
	void SetCarryPlacementFeedback(const FText& Feedback);

	/** Optional generic panel for slots without a dedicated layout panel. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SlotSectionsPanel;

	/** Receives LeftPocket and RightPocket sections side by side. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> PocketSectionsPanel;

	/** Receives the ShirtPocket section; center this panel in the layout. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> ShirtPocketPanel;

	/** Receives the Storage section when storage is configured. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> StorageSectionsPanel;

	/** Optional footer label named SelectedItemText. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedItemText;

	/** Optional buttons named HoldButton and DropButton. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HoldButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DropButton;

	/** Cursor overlay widgets in a full-screen Canvas Panel. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> CarryPreviewImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CarryPreviewFeedbackText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|UI")
	TSubclassOf<ULibInventorySlotSectionWidget> SlotSectionWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<ULibInventoryComponent> InventoryComponent;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<ULibInventoryCellWidget> SelectedCell;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<ULibInventoryCellWidget> HoveredCell;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<ULibInventoryItemInstance> SelectedItem;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ULibInventoryCellWidget>> InventoryCells;

	UPROPERTY(Transient)
	TObjectPtr<ULibInventoryCellWidget> DragSourceCell;

	UPROPERTY(Transient)
	TObjectPtr<ULibInventoryItemInstance> DraggedItem;

	UPROPERTY(Transient)
	TObjectPtr<ULibInventoryCellWidget> DragHoveredCell;

	FVector2D DragStartMousePosition = FVector2D::ZeroVector;
	bool bDragCandidate = false;
	bool bDraggingInventoryItem = false;
};
