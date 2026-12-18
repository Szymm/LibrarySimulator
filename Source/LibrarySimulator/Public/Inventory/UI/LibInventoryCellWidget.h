// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/InventoryTypes.h"
#include "LibInventoryCellWidget.generated.h"

class UImage;
class UBorder;
class ULibInventoryCellWidget;
class ULibInventoryItemInstance;
class UTextBlock;
struct FGeometry;
struct FPointerEvent;
class FReply;

DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnInventoryCellHovered,
	ULibInventoryCellWidget*
);

DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnInventoryCellClicked,
	ULibInventoryCellWidget*
);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnInventoryCellDrag,
	ULibInventoryCellWidget*
);

/** One visual cell in an inventory slot section. */
UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API ULibInventoryCellWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void SetupCell(
		EInventorySlot InSlot,
		int32 InCellIndex,
		ULibInventoryItemInstance* InItem
	);

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	EInventorySlot SlotType = EInventorySlot::None;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	int32 CellIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<ULibInventoryItemInstance> ItemInstance = nullptr;

	UFUNCTION(BlueprintPure, Category = "Inventory|UI")
	bool HasItem() const;

	void SetSelected(bool bSelected);
	void SetDragVisualHidden(bool bHidden);
	void SetDragHoverHighlight(bool bHighlighted);

	FOnInventoryCellHovered OnCellHovered;
	FOnInventoryCellHovered OnCellUnhovered;
	FOnInventoryCellClicked OnCellClicked;
	FOnInventoryCellDrag OnCellDragStarted;
	FOnInventoryCellDrag OnCellDragReleased;

protected:
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;

	void UpdateBorderColor();

	/** Name the outer cell border CellBorder in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> CellBorder;

	/** Optional widget named ItemIconImage in the derived Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage;

	/** Optional widget named ItemNameText in the derived Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory|UI|Highlight")
	FLinearColor IdleBorderColor = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Inventory|UI|Highlight")
	FLinearColor HoverBorderColor = FLinearColor(1.0f, 0.8f, 0.05f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Inventory|UI|Highlight")
	FLinearColor SelectedBorderColor = FLinearColor(1.0f, 0.95f, 0.1f, 1.0f);

	bool bIsHovered = false;
	bool bIsSelected = false;
	bool bDragVisualHidden = false;
	bool bIsDragHoverHighlighted = false;
	FVector2D MouseDownScreenPosition = FVector2D::ZeroVector;
	bool bDragStarted = false;
};
