// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/UI/LibInventoryScreenWidget.h"

#include "Components/PanelWidget.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Character/PlayerCharacter.h"
#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryContainer.h"
#include "Inventory/InventoryItemVariantData.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Inventory/UI/LibInventoryCellWidget.h"
#include "Inventory/UI/LibInventorySlotSectionWidget.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/PickableItemBase.h"
#include "InputCoreTypes.h"
#include "Logging/LibraryLogCategories.h"

void ULibInventoryScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (HoldButton)
	{
		HoldButton->OnClicked.AddUniqueDynamic(
			this,
			&ThisClass::HandleHoldButtonClicked);
	}
	if (DropButton)
	{
		DropButton->OnClicked.AddUniqueDynamic(
			this,
			&ThisClass::HandleDropButtonClicked);
	}

	RefreshCarryPreview();
	UpdateSelectionPresentation();
}

void ULibInventoryScreenWidget::NativeTick(
	const FGeometry& MyGeometry,
	float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bDraggingInventoryItem)
	{
		ULibInventoryCellWidget* NewDragHoveredCell = FindCellUnderCursor();
		if (DragHoveredCell.Get() != NewDragHoveredCell)
		{
			if (IsValid(DragHoveredCell))
			{
				DragHoveredCell->SetDragHoverHighlight(false);
			}
			DragHoveredCell = NewDragHoveredCell;
			if (IsValid(DragHoveredCell))
			{
				DragHoveredCell->SetDragHoverHighlight(true);
			}
		}
		UpdateCarryPlacementFeedback(NewDragHoveredCell);
	}
	UpdateCarryPreviewPosition();
}

void ULibInventoryScreenWidget::HandleInventoryDragStarted(
	ULibInventoryCellWidget* CellWidget)
{
	if (!IsValid(CellWidget) || !CellWidget->HasItem())
	{
		return;
	}

	DragSourceCell = CellWidget;
	DraggedItem = CellWidget->ItemInstance;
	bDragCandidate = true;
	bDraggingInventoryItem = true;
	CellWidget->SetDragVisualHidden(true);
	CellWidget->SetDragHoverHighlight(false);
	DragHoveredCell = nullptr;
	RefreshCarryPreview();
	UE_LOG(LogLibraryInventory, Log,
		TEXT("Inventory drag started: item %s from %s cell %d."),
		*GetNameSafe(DraggedItem),
		*UEnum::GetValueAsString(CellWidget->SlotType),
		CellWidget->CellIndex);
}

void ULibInventoryScreenWidget::HandleInventoryDragReleased(
	ULibInventoryCellWidget* CellWidget)
{
	if (!bDraggingInventoryItem || !IsValid(DragSourceCell)
		|| !IsValid(InventoryComponent))
	{
		FinishInventoryDrag();
		return;
	}

	ULibInventoryCellWidget* DestinationCell = FindCellUnderCursor();
	if (!IsValid(DestinationCell))
	{
		UE_LOG(LogLibraryInventory, Log,
			TEXT("Inventory drag canceled: released outside an inventory cell."));
		FinishInventoryDrag();
		return;
	}

	FText FailureReason;
	if (!InventoryComponent->TryMoveItem(
		DragSourceCell->SlotType,
		DragSourceCell->CellIndex,
		DestinationCell->SlotType,
		DestinationCell->CellIndex,
		FailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("Inventory drag rejected from %s cell %d to %s cell %d. Reason: %s"),
			*UEnum::GetValueAsString(DragSourceCell->SlotType),
			DragSourceCell->CellIndex,
			*UEnum::GetValueAsString(DestinationCell->SlotType),
			DestinationCell->CellIndex,
			*FailureReason.ToString());
		FinishInventoryDrag(true, FailureReason);
		return;
	}

	UE_LOG(LogLibraryInventory, Log,
		TEXT("Inventory drag moved item to %s cell %d."),
		*UEnum::GetValueAsString(DestinationCell->SlotType),
		DestinationCell->CellIndex);
	FinishInventoryDrag();
	RebuildInventoryLayout();
	RefreshCarryPreview();
}

void ULibInventoryScreenWidget::HandleHoldButtonClicked()
{
	APlayerCharacter* Character =
		Cast<APlayerCharacter>(GetOwningPlayerPawn());
	if (!IsValid(Character)
		|| !IsValid(InventoryComponent)
		|| !IsValid(SelectedCell)
		|| !IsValid(SelectedItem))
	{
		return;
	}

	FText FailureReason;
	if (!InventoryComponent->TryHoldItemInHands(
		SelectedCell->SlotType,
		SelectedCell->CellIndex,
		FailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("Could not hold selected inventory item. Reason: %s"),
			*FailureReason.ToString());
		return;
	}

	Character->CloseInventoryUIAfterHold();
}

void ULibInventoryScreenWidget::HandleDropButtonClicked()
{
	if (!IsValid(InventoryComponent)
		|| !IsValid(SelectedCell)
		|| !IsValid(SelectedItem))
	{
		return;
	}

	FText FailureReason;
	if (!InventoryComponent->TryDropItemToWorld(
		SelectedCell->SlotType,
		SelectedCell->CellIndex,
		FailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("Could not drop selected inventory item. Reason: %s"),
			*FailureReason.ToString());
		return;
	}

	RebuildInventoryLayout();
}

bool ULibInventoryScreenWidget::InitializeFromInventory(
	ULibInventoryComponent* InInventoryComponent)
{
	if (!IsValid(InInventoryComponent))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot build inventory UI: inventory component is invalid."),
			*GetNameSafe(this));
		return false;
	}

	InventoryComponent = InInventoryComponent;
	return RebuildInventoryLayout();
}

bool ULibInventoryScreenWidget::RebuildInventoryLayout()
{
	if (!IsValid(InventoryComponent)
		|| !IsValid(InventoryComponent->GetContainer()))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot build inventory UI: inventory is not initialized."),
			*GetNameSafe(this));
		return false;
	}

	if ((!SlotSectionsPanel
		&& !PocketSectionsPanel
		&& !ShirtPocketPanel
		&& !StorageSectionsPanel)
		|| !SlotSectionWidgetClass)
	{
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s needs at least one slot panel and SlotSectionWidgetClass configured."),
			*GetNameSafe(this));
		return false;
	}

	if (SlotSectionsPanel)
	{
		SlotSectionsPanel->ClearChildren();
	}
	if (PocketSectionsPanel)
	{
		PocketSectionsPanel->ClearChildren();
	}
	if (ShirtPocketPanel)
	{
		ShirtPocketPanel->ClearChildren();
	}
	if (StorageSectionsPanel)
	{
		StorageSectionsPanel->ClearChildren();
	}
	InventoryCells.Reset();
	HoveredCell = nullptr;
	SetCarryPlacementFeedback(FText::GetEmpty());

	for (const FLibInventorySlot& SlotData :
		InventoryComponent->GetContainer()->GetSlots())
	{
		ULibInventorySlotSectionWidget* SectionWidget =
			CreateWidget<ULibInventorySlotSectionWidget>(
				GetOwningPlayer(),
				SlotSectionWidgetClass
			);

		if (!SectionWidget)
		{
			UE_LOG(LogLibraryInventory, Error,
				TEXT("%s could not create UI for inventory slot %s."),
				*GetNameSafe(this),
				*UEnum::GetValueAsString(SlotData.Setup.Slot));
			return false;
		}

		SectionWidget->OnCellHovered.AddUObject(
			this,
			&ThisClass::HandleCellHovered
		);
		SectionWidget->OnCellUnhovered.AddUObject(
			this,
			&ThisClass::HandleCellUnhovered
		);
		SectionWidget->OnCellClicked.AddUObject(
			this,
			&ThisClass::HandleCellClicked
		);
		SectionWidget->OnCellCreated.AddUObject(
			this,
			&ThisClass::HandleCellCreated
		);
		SectionWidget->OnCellDragStarted.AddUObject(
			this,
			&ThisClass::HandleInventoryDragStarted
		);
		SectionWidget->OnCellDragReleased.AddUObject(
			this,
			&ThisClass::HandleInventoryDragReleased
		);
		SectionWidget->SetupSection(SlotData);
		UPanelWidget* TargetPanel = nullptr;
		switch (SlotData.Setup.Slot)
		{
		case EInventorySlot::LeftPocket:
		case EInventorySlot::RightPocket:
			TargetPanel = PocketSectionsPanel;
			break;

		case EInventorySlot::ShirtPocket:
			TargetPanel = ShirtPocketPanel;
			break;

		case EInventorySlot::Storage:
			TargetPanel = StorageSectionsPanel;
			break;

		default:
			break;
		}

		if (!TargetPanel)
		{
			TargetPanel = SlotSectionsPanel;
		}

		if (!TargetPanel)
		{
			UE_LOG(LogLibraryInventory, Error,
				TEXT("%s has no layout panel for inventory slot %s."),
				*GetNameSafe(this),
				*UEnum::GetValueAsString(SlotData.Setup.Slot));
			return false;
		}

		UPanelSlot* AddedSlot = TargetPanel->AddChild(SectionWidget);
		if (UHorizontalBoxSlot* HorizontalSlot =
			Cast<UHorizontalBoxSlot>(AddedSlot))
		{
			HorizontalSlot->SetPadding(FMargin(8.0f));
		}
	}

	ClearSelection();
	return true;
}

void ULibInventoryScreenWidget::HandleCellHovered(
	ULibInventoryCellWidget* CellWidget)
{
	HoveredCell = CellWidget;
	UpdateSelectionPresentation();
	UpdateCarryPlacementFeedback(CellWidget);
}

void ULibInventoryScreenWidget::HandleCellCreated(
	ULibInventoryCellWidget* CellWidget)
{
	if (IsValid(CellWidget))
	{
		InventoryCells.Add(CellWidget);
	}
}

void ULibInventoryScreenWidget::HandleCellUnhovered(
	ULibInventoryCellWidget* CellWidget)
{
	if (HoveredCell.Get() == CellWidget)
	{
		HoveredCell = nullptr;
		UpdateSelectionPresentation();
		SetCarryPlacementFeedback(FText::GetEmpty());
	}
}

void ULibInventoryScreenWidget::HandleCellClicked(
	ULibInventoryCellWidget* CellWidget)
{
	if (IsValid(CellWidget) && GetCurrentlyHeldPickable())
	{
		if (!IsValid(InventoryComponent))
		{
			SetCarryPlacementFeedback(
				FText::FromString(TEXT("Inventory is unavailable.")));
			return;
		}

		FText FailureReason;
		if (!InventoryComponent->TryStoreHeldItemInCell(
			CellWidget->SlotType,
			CellWidget->CellIndex,
			FailureReason))
		{
			SetCarryPlacementFeedback(FailureReason);
			return;
		}

		SetCarryPlacementFeedback(FText::GetEmpty());
		RebuildInventoryLayout();
		RefreshCarryPreview();
		return;
	}

	if (!IsValid(CellWidget) || !CellWidget->HasItem())
	{
		ClearSelection();
		return;
	}

	if (SelectedCell.Get() == CellWidget)
	{
		ClearSelection();
		return;
	}

	if (IsValid(SelectedCell.Get()))
	{
		SelectedCell->SetSelected(false);
	}

	SelectedCell = CellWidget;
	SelectedItem = CellWidget->ItemInstance;
	SelectedCell->SetSelected(true);
	UpdateSelectionPresentation();
}

void ULibInventoryScreenWidget::ClearSelection()
{
	if (IsValid(SelectedCell))
	{
		SelectedCell->SetSelected(false);
	}

	SelectedCell = nullptr;
	SelectedItem = nullptr;
	UpdateSelectionPresentation();
}

void ULibInventoryScreenWidget::UpdateSelectionPresentation()
{
	const bool bHasSelection = IsValid(SelectedItem.Get());
	ULibInventoryItemInstance* ItemToPreview = nullptr;

	if (IsValid(HoveredCell.Get()) && HoveredCell->HasItem())
	{
		ItemToPreview = HoveredCell->ItemInstance;
	}
	else if (bHasSelection)
	{
		ItemToPreview = SelectedItem;
	}

	if (SelectedItemText)
	{
		SelectedItemText->SetText(
			IsValid(ItemToPreview)
				? FText::Format(
					NSLOCTEXT("LibraryInventory", "SelectedItemLabel", "Item: {0}"),
					GetItemDisplayName(ItemToPreview))
				: FText::FromString(TEXT("Item:"))
		);
	}

	if (HoldButton)
	{
		HoldButton->SetIsEnabled(bHasSelection);
	}

	if (DropButton)
	{
		DropButton->SetIsEnabled(bHasSelection);
	}
}

FText ULibInventoryScreenWidget::GetItemDisplayName(
	ULibInventoryItemInstance* Item) const
{
	if (!IsValid(Item))
	{
		return FText::GetEmpty();
	}

	FLibInventoryItemVariantData VariantData;
	if (Item->GetVariantData(VariantData)
		&& !VariantData.DisplayName.IsEmpty())
	{
		return VariantData.DisplayName;
	}

	if (const ULibInventoryItemDefinition* Definition = Item->GetDefinition())
	{
		return FText::FromString(Definition->GetName());
	}

	return FText::GetEmpty();
}

APickableItemBase* ULibInventoryScreenWidget::GetCurrentlyHeldPickable() const
{
	const APlayerCharacter* Character =
		Cast<APlayerCharacter>(GetOwningPlayerPawn());
	const UCarryComponent* CarryComponent =
		IsValid(Character) ? Character->GetCarryComponent() : nullptr;
	return IsValid(CarryComponent)
		? Cast<APickableItemBase>(CarryComponent->GetHeldItem())
		: nullptr;
}

void ULibInventoryScreenWidget::RefreshCarryPreview()
{
	const ULibInventoryItemDefinition* PreviewDefinition = nullptr;
	if (bDraggingInventoryItem && IsValid(DraggedItem))
	{
		PreviewDefinition = DraggedItem->GetDefinition();
	}
	else if (APickableItemBase* HeldPickable = GetCurrentlyHeldPickable())
	{
		PreviewDefinition = HeldPickable->GetInventoryItemDefinition();
	}

	UTexture2D* ItemIcon = nullptr;
	if (IsValid(PreviewDefinition))
	{
		ItemIcon = PreviewDefinition->Icon;
	}

	if (CarryPreviewImage)
	{
		CarryPreviewImage->SetBrushFromTexture(ItemIcon);
		CarryPreviewImage->SetVisibility(
			ItemIcon ? ESlateVisibility::HitTestInvisible
				: ESlateVisibility::Collapsed);
	}

	if (!IsValid(GetCurrentlyHeldPickable()) && !bDraggingInventoryItem)
	{
		SetCarryPlacementFeedback(FText::GetEmpty());
	}
}

void ULibInventoryScreenWidget::UpdateCarryPreviewPosition()
{
	const bool bShowImage = CarryPreviewImage
		&& CarryPreviewImage->GetVisibility() != ESlateVisibility::Collapsed;
	const bool bShowFeedback = CarryPreviewFeedbackText
		&& CarryPreviewFeedbackText->GetVisibility() != ESlateVisibility::Collapsed;
	if (!bShowImage && !bShowFeedback)
	{
		return;
	}

	const FVector2D ViewportMousePosition =
		UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	const FVector2D AbsoluteMousePosition =
		GetCachedGeometry().LocalToAbsolute(ViewportMousePosition);
	const FVector2D LocalMousePosition =
		GetCachedGeometry().AbsoluteToLocal(AbsoluteMousePosition);
	const FVector2D IconPosition = LocalMousePosition + FVector2D(28.0f, 28.0f);

	if (CarryPreviewImage)
	{
		if (UCanvasPanelSlot* ImageSlot =
			Cast<UCanvasPanelSlot>(CarryPreviewImage->Slot))
		{
			ImageSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			ImageSlot->SetPosition(IconPosition);
		}
	}

	if (CarryPreviewFeedbackText)
	{
		if (UCanvasPanelSlot* FeedbackSlot =
			Cast<UCanvasPanelSlot>(CarryPreviewFeedbackText->Slot))
		{
			FeedbackSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			FeedbackSlot->SetPosition(IconPosition + FVector2D(0.0f, -38.0f));
		}
	}
}

void ULibInventoryScreenWidget::UpdateCarryPlacementFeedback(
	ULibInventoryCellWidget* CellWidget)
{
	if (bDraggingInventoryItem && IsValid(DragSourceCell))
	{
		if (!IsValid(CellWidget)
			|| (CellWidget == DragSourceCell.Get()))
		{
			SetCarryPlacementFeedback(FText::GetEmpty());
			return;
		}

		FText Feedback;
		if (IsValid(InventoryComponent)
			&& !InventoryComponent->CanMoveItemToCell(
				DragSourceCell->SlotType,
				DragSourceCell->CellIndex,
				CellWidget->SlotType,
				CellWidget->CellIndex,
				Feedback))
		{
			SetCarryPlacementFeedback(Feedback);
			return;
		}

		SetCarryPlacementFeedback(FText::GetEmpty());
		return;
	}

	if (!IsValid(CellWidget) || !GetCurrentlyHeldPickable())
	{
		SetCarryPlacementFeedback(FText::GetEmpty());
		return;
	}

	FText Feedback;
	if (IsValid(InventoryComponent)
		&& !InventoryComponent->CanStoreHeldItemInCell(
			CellWidget->SlotType,
			CellWidget->CellIndex,
			Feedback))
	{
		SetCarryPlacementFeedback(Feedback);
		return;
	}

	SetCarryPlacementFeedback(FText::GetEmpty());
}

ULibInventoryCellWidget* ULibInventoryScreenWidget::FindCellUnderCursor()
{
	const FVector2D ViewportMousePosition =
		UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	const FVector2D AbsoluteCursorPosition =
		GetCachedGeometry().LocalToAbsolute(ViewportMousePosition);
	for (const TObjectPtr<ULibInventoryCellWidget>& Cell : InventoryCells)
	{
		if (IsValid(Cell)
			&& Cell->GetCachedGeometry().IsUnderLocation(AbsoluteCursorPosition))
		{
			return Cell;
		}
	}
	return nullptr;
}

void ULibInventoryScreenWidget::FinishInventoryDrag(
	bool bKeepFailureFeedback,
	const FText& FailureFeedback)
{
	if (IsValid(DragSourceCell))
	{
		DragSourceCell->SetDragVisualHidden(false);
	}
	if (IsValid(DragHoveredCell))
	{
		DragHoveredCell->SetDragHoverHighlight(false);
	}

	bDragCandidate = false;
	bDraggingInventoryItem = false;
	DragStartMousePosition = FVector2D::ZeroVector;
	DragSourceCell = nullptr;
	DraggedItem = nullptr;
	DragHoveredCell = nullptr;

	RefreshCarryPreview();
	if (bKeepFailureFeedback && !FailureFeedback.IsEmpty())
	{
		SetCarryPlacementFeedback(FailureFeedback);
	}
	else
	{
		SetCarryPlacementFeedback(FText::GetEmpty());
	}
}

void ULibInventoryScreenWidget::SetCarryPlacementFeedback(
	const FText& Feedback)
{
	if (!CarryPreviewFeedbackText)
	{
		return;
	}

	CarryPreviewFeedbackText->SetText(Feedback);
	CarryPreviewFeedbackText->SetColorAndOpacity(
		FSlateColor(FLinearColor(1.0f, 0.12f, 0.12f, 1.0f)));
	CarryPreviewFeedbackText->SetVisibility(
		Feedback.IsEmpty()
			? ESlateVisibility::Collapsed
			: ESlateVisibility::HitTestInvisible);
}
