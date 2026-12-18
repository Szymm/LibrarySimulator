// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/UI/LibInventorySlotSectionWidget.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridSlot.h"
#include "Inventory/UI/LibInventoryCellWidget.h"
#include "Logging/LibraryLogCategories.h"

void ULibInventorySlotSectionWidget::SetupSection(
	const FLibInventorySlot& SlotData)
{
	SlotType = SlotData.Setup.Slot;
	SlotDisplayName = SlotData.Setup.DisplayName;

	if (SlotDisplayName.IsEmpty())
	{
		if (const UEnum* SlotEnum = StaticEnum<EInventorySlot>())
		{
			SlotDisplayName = SlotEnum->GetDisplayNameTextByValue(
				static_cast<int64>(SlotType)
			);
		}
	}

	if (SectionTitle)
	{
		SectionTitle->SetText(SlotDisplayName);
	}

	if (!CellsPanel)
	{
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s is missing the required CellsPanel widget."),
			*GetNameSafe(this));
		return;
	}

	if (!CellWidgetClass)
	{
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s has no CellWidgetClass assigned."),
			*GetNameSafe(this));
		return;
	}

	CellsPanel->ClearChildren();
	const int32 SafeColumnsPerRow = FMath::Max(1, ColumnsPerRow);

	for (int32 CellIndex = 0; CellIndex < SlotData.Cells.Num(); ++CellIndex)
	{
		ULibInventoryCellWidget* CellWidget = CreateWidget<ULibInventoryCellWidget>(
			GetOwningPlayer(),
			CellWidgetClass
		);

		if (!CellWidget)
		{
			UE_LOG(LogLibraryInventory, Error,
				TEXT("%s could not create cell %d for slot %s."),
				*GetNameSafe(this),
				CellIndex,
				*UEnum::GetValueAsString(SlotType));
			continue;
		}

		CellWidget->SetupCell(
			SlotType,
			CellIndex,
			SlotData.Cells[CellIndex]
		);
		CellWidget->OnCellHovered.AddUObject(
			this,
			&ThisClass::HandleCellHovered
		);
		CellWidget->OnCellUnhovered.AddUObject(
			this,
			&ThisClass::HandleCellUnhovered
		);
		CellWidget->OnCellClicked.AddUObject(
			this,
			&ThisClass::HandleCellClicked
		);
		CellWidget->OnCellDragStarted.AddUObject(
			this,
			&ThisClass::HandleCellDragStarted
		);
		CellWidget->OnCellDragReleased.AddUObject(
			this,
			&ThisClass::HandleCellDragReleased
		);

		if (UUniformGridSlot* GridSlot = Cast<UUniformGridSlot>(
			CellsPanel->AddChild(CellWidget)))
		{
			GridSlot->SetRow(CellIndex / SafeColumnsPerRow);
			GridSlot->SetColumn(CellIndex % SafeColumnsPerRow);
		}
		OnCellCreated.Broadcast(CellWidget);
	}
}

void ULibInventorySlotSectionWidget::HandleCellHovered(
	ULibInventoryCellWidget* CellWidget)
{
	OnCellHovered.Broadcast(CellWidget);
}

void ULibInventorySlotSectionWidget::HandleCellUnhovered(
	ULibInventoryCellWidget* CellWidget)
{
	OnCellUnhovered.Broadcast(CellWidget);
}

void ULibInventorySlotSectionWidget::HandleCellClicked(
	ULibInventoryCellWidget* CellWidget)
{
	OnCellClicked.Broadcast(CellWidget);
}

void ULibInventorySlotSectionWidget::HandleCellDragStarted(
	ULibInventoryCellWidget* CellWidget)
{
	OnCellDragStarted.Broadcast(CellWidget);
}

void ULibInventorySlotSectionWidget::HandleCellDragReleased(
	ULibInventoryCellWidget* CellWidget)
{
	OnCellDragReleased.Broadcast(CellWidget);
}
