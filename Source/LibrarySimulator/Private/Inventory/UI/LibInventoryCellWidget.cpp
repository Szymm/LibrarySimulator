// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/UI/LibInventoryCellWidget.h"

#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "Inventory/InventoryItemVariantData.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Input/Reply.h"

bool ULibInventoryCellWidget::HasItem() const
{
	return IsValid(ItemInstance);
}

void ULibInventoryCellWidget::SetSelected(bool bSelected)
{
	bIsSelected = bSelected;
	UpdateBorderColor();
}

void ULibInventoryCellWidget::NativeOnMouseEnter(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = true;
	UpdateBorderColor();
	OnCellHovered.Broadcast(this);
}

void ULibInventoryCellWidget::NativeOnMouseLeave(
	const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;
	UpdateBorderColor();
	OnCellUnhovered.Broadcast(this);
}

FReply ULibInventoryCellWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnCellClicked.Broadcast(this);
		if (HasItem())
		{
			MouseDownScreenPosition = InMouseEvent.GetScreenSpacePosition();
			bDragStarted = false;
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply ULibInventoryCellWidget::NativeOnMouseMove(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton)
		&& !bDragStarted
		&& FVector2D::Distance(
			InMouseEvent.GetScreenSpacePosition(),
			MouseDownScreenPosition) >= 6.0f)
	{
		bDragStarted = true;
		OnCellDragStarted.Broadcast(this);
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply ULibInventoryCellWidget::NativeOnMouseButtonUp(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (bDragStarted)
		{
			OnCellDragReleased.Broadcast(this);
		}
		bDragStarted = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void ULibInventoryCellWidget::SetDragVisualHidden(bool bHidden)
{
	bDragVisualHidden = bHidden;
	if (ItemIconImage)
	{
		ItemIconImage->SetVisibility(
			!bDragVisualHidden && HasItem() && ItemInstance->GetDefinition()
				&& ItemInstance->GetDefinition()->Icon
				? ESlateVisibility::Visible
				: ESlateVisibility::Collapsed);
	}
}

void ULibInventoryCellWidget::SetDragHoverHighlight(bool bHighlighted)
{
	bIsDragHoverHighlighted = bHighlighted;
	if (bHighlighted)
	{
		bIsHovered = false;
	}
	UpdateBorderColor();
}

void ULibInventoryCellWidget::UpdateBorderColor()
{
	if (!CellBorder)
	{
		return;
	}

	const FLinearColor NewColor = bIsDragHoverHighlighted
		? HoverBorderColor
		: (bIsSelected
			? SelectedBorderColor
			: (bIsHovered ? HoverBorderColor : IdleBorderColor));

	CellBorder->SetBrushColor(NewColor);
}

void ULibInventoryCellWidget::SetupCell(
	EInventorySlot InSlot,
	int32 InCellIndex,
	ULibInventoryItemInstance* InItem)
{
	SlotType = InSlot;
	CellIndex = InCellIndex;
	ItemInstance = InItem;

	UTexture2D* ItemIcon = nullptr;
	FText ItemDisplayName;

	if (IsValid(ItemInstance))
	{
		if (const ULibInventoryItemDefinition* Definition =
			ItemInstance->GetDefinition())
		{
			ItemIcon = Definition->Icon;
			ItemDisplayName = FText::FromString(Definition->GetName());
		}

		FLibInventoryItemVariantData VariantData;
		if (ItemInstance->GetVariantData(VariantData)
			&& !VariantData.DisplayName.IsEmpty())
		{
			ItemDisplayName = VariantData.DisplayName;
		}
	}

	if (ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemIcon);
		ItemIconImage->SetVisibility(
			ItemIcon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed
		);
	}

	if (ItemNameText)
	{
		ItemNameText->SetText(FText::GetEmpty());
		ItemNameText->SetVisibility(ESlateVisibility::Collapsed);
	}

	UpdateBorderColor();
}
