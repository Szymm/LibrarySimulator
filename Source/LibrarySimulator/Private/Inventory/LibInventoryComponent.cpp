// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Inventory/LibInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "UI/LibPlayerMessages.h"
#include "Inventory/LibInventoryContainer.h"
#include "Inventory/LibInventoryDefaultsDataAsset.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Character/PlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractionComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"

namespace
{
	ULibInventoryItemInstance* FindInventoryItem(
		const ULibInventoryContainer* InContainer,
		EInventorySlot Slot,
		int32 CellIndex)
	{
		if (!IsValid(InContainer))
		{
			return nullptr;
		}

		for (const FLibInventorySlot& SlotData : InContainer->GetSlots())
		{
			if (SlotData.Setup.Slot == Slot
				&& SlotData.Cells.IsValidIndex(CellIndex))
			{
				return SlotData.Cells[CellIndex];
			}
		}

		return nullptr;
	}

	APickableItemBase* SpawnPickableFromInventoryItem(
		APlayerCharacter* Character,
		ULibInventoryItemInstance* Item,
		FText& OutFailureReason)
	{
		if (!IsValid(Character)
			|| !IsValid(Character->GetHoldPoint())
			|| !IsValid(Item)
			|| !IsValid(Item->GetDefinition()))
		{
			OutFailureReason = FText::FromString(
				TEXT("Player, hold point, item, or item definition is invalid."));
			return nullptr;
		}

		ULibInventoryItemDefinition* Definition = Item->GetDefinition();
		UClass* WorldActorClass = Definition->WorldActorClass.Get();
		if (!IsValid(WorldActorClass)
			|| !WorldActorClass->IsChildOf(APickableItemBase::StaticClass()))
		{
			OutFailureReason = FText::FromString(
				TEXT("The item's World Actor Class must derive from APickableItemBase."));
			return nullptr;
		}

		UWorld* World = Character->GetWorld();
		if (!IsValid(World))
		{
			OutFailureReason = FText::FromString(
				TEXT("The player has no valid world to spawn the item into."));
			return nullptr;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = Character;
		SpawnParameters.Instigator = Character;
		SpawnParameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		APickableItemBase* SpawnedPickable = World->SpawnActor<APickableItemBase>(
			WorldActorClass,
			Character->GetHoldPoint()->GetComponentTransform(),
			SpawnParameters
		);

		if (!IsValid(SpawnedPickable)
			|| !SpawnedPickable->InitializeFromInventoryItem(Item))
		{
			if (IsValid(SpawnedPickable))
			{
				SpawnedPickable->Destroy();
			}

			OutFailureReason = FText::FromString(
				TEXT("Could not spawn or initialize the item's pickup actor."));
			return nullptr;
		}

		return SpawnedPickable;
	}
}

ULibInventoryComponent::ULibInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

bool ULibInventoryComponent::InitializeInventory(
	FText& OutFailureReason)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		OutFailureReason = FText::FromString(
			TEXT("Inventory initialization must run on the server."));
		return false;
	}

	if (!IsValid(DefaultInventory))
	{
		OutFailureReason = FText::FromString(
			TEXT("Default inventory asset is not assigned."));
		return false;
	}

	Container = NewObject<ULibInventoryContainer>(this);
	
	bool bResult = Container->InitializeFromDefaults(
		DefaultInventory,
		OutFailureReason);
	
	if (bResult)
	{
		RefreshInventorySnapshot();
		UE_LOG(
			LogLibraryInventory,
			Log,
			TEXT("%s initialized its inventory from %s."),
			*GetNameSafe(GetOwner()),
			*GetNameSafe(DefaultInventory)
		);
	}
	else
	{
		UE_LOG(
			LogLibraryInventory,
			Warning,
			TEXT("%s failed to initialized its inventory from %s. Reason: %s"),
			*GetNameSafe(GetOwner()),
			*GetNameSafe(DefaultInventory),
			*OutFailureReason.ToString()
		);
	}
	
	return bResult;
}

bool ULibInventoryComponent::TryAddItem(
    ULibInventoryItemDefinition* Definition,
    EInventorySlot Slot,
    int32& OutCellIndex,
    FText& OutFailureReason)
{
    OutCellIndex = INDEX_NONE;

    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not add item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add an item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add item %s to slot %s: inventory container is not initialized."),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition),
            *UEnum::GetValueAsString(Slot)
        );

        return false;
    }

    if (!IsValid(Definition))
    {
        OutFailureReason = FText::FromString(
            TEXT("Item definition is invalid.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not add item to slot %s: item definition is invalid."),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot)
        );

        return false;
    }

    ULibInventoryItemInstance* NewItem =
        NewObject<ULibInventoryItemInstance>(Container);

    if (!IsValid(NewItem))
    {
        OutFailureReason = FText::FromString(
            TEXT("Could not create an inventory item instance.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("%s could not create an item instance for definition %s."),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition)
        );

        return false;
    }

    NewItem->Initialize(Definition);

    if (!Container->TryAddItem(
            NewItem,
            Slot,
            OutCellIndex,
            OutFailureReason))
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to add item %s to slot %s. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Definition),
            *UEnum::GetValueAsString(Slot),
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s added item %s to slot %s, cell %d."),
        *GetNameSafe(GetOwner()),
        *GetNameSafe(Definition),
        *UEnum::GetValueAsString(Slot),
        OutCellIndex
    );

    RefreshInventorySnapshot();
    return true;
}

bool ULibInventoryComponent::TryAddItemToAnyAllowedSlot(
	ULibInventoryItemDefinition* Definition,
	FName VariantId,
	int32& OutCellIndex,
	EInventorySlot& OutSlot,
	FText& OutFailureReason)
{
	OutCellIndex = INDEX_NONE;
	OutSlot = EInventorySlot::None;
	if (!IsValid(Definition) || !Definition->bCanBeStoredInInventory
		|| !IsValid(Container) || !GetOwner() || !GetOwner()->HasAuthority())
	{
		OutFailureReason = FText::FromString(TEXT("Item cannot be stored or inventory is unavailable."));
		return false;
	}
	ULibInventoryItemInstance* NewItem = NewObject<ULibInventoryItemInstance>(Container);
	if (!IsValid(NewItem))
	{
		OutFailureReason = FText::FromString(TEXT("Could not create inventory item instance."));
		return false;
	}
	NewItem->Initialize(Definition, VariantId);
	FText LastReason = FText::FromString(TEXT("No compatible inventory slot has space."));
	for (const FLibInventorySlot& SlotData : Container->GetSlots())
	{
		const EInventorySlot Slot = SlotData.Setup.Slot;
		if (!Definition->AllowedSlots.IsEmpty()
			&& !Definition->AllowedSlots.Contains(Slot))
		{
			continue;
		}
		int32 AddedIndex = INDEX_NONE;
		if (Container->TryAddItem(NewItem, Slot, AddedIndex, LastReason))
		{
			RefreshInventorySnapshot();
			OutSlot = Slot;
			OutCellIndex = AddedIndex;
			OutFailureReason = FText::GetEmpty();
			return true;
		}
	}
	OutFailureReason = LastReason;
	return false;
}

bool ULibInventoryComponent::TryRemoveItem(
    EInventorySlot Slot,
    int32 CellIndex,
    ULibInventoryItemInstance*& OutRemovedItem,
    FText& OutFailureReason)
{
    OutRemovedItem = nullptr;

    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not remove item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not remove an item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not remove item from slot %s, cell %d: inventory container is not initialized."),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot),
            CellIndex
        );

        return false;
    }

    const bool bRemoved = Container->TryRemoveItem(
        Slot,
        CellIndex,
        OutRemovedItem,
        OutFailureReason
    );

    if (!bRemoved)
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to remove item from slot %s, cell %d. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(Slot),
            CellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s removed item %s from slot %s, cell %d."),
        *GetNameSafe(GetOwner()),
        *GetNameSafe(OutRemovedItem),
        *UEnum::GetValueAsString(Slot),
        CellIndex
    );

    RefreshInventorySnapshot();
    return true;
}

bool ULibInventoryComponent::TryDropItemToWorld(
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason)
{
	OutFailureReason = FText::GetEmpty();
	APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner());

	if (!Character || !Character->HasAuthority() || !IsValid(Container))
	{
		OutFailureReason = FText::FromString(
			TEXT("Drop requires an authoritative player with an initialized inventory."));
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot drop slot %s cell %d: player authority or inventory is invalid."),
			*GetNameSafe(GetOwner()),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	ULibInventoryItemInstance* Item = FindInventoryItem(Container, Slot, CellIndex);
	if (!IsValid(Item))
	{
		OutFailureReason = FText::FromString(
			TEXT("The selected inventory cell is empty or invalid."));
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot drop slot %s cell %d: selected cell is empty or invalid."),
			*GetNameSafe(Character),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	APickableItemBase* SpawnedPickable = SpawnPickableFromInventoryItem(
		Character,
		Item,
		OutFailureReason);
	if (!IsValid(SpawnedPickable))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s could not drop item %s from %s cell %d. Reason: %s"),
			*GetNameSafe(Character),
			*GetNameSafe(Item->GetDefinition()),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*OutFailureReason.ToString());
		return false;
	}

	ULibInventoryItemInstance* RemovedItem = nullptr;
	if (!TryRemoveItem(Slot, CellIndex, RemovedItem, OutFailureReason))
	{
		SpawnedPickable->Destroy();
		return false;
	}

	if (!SpawnedPickable->DropToWorld(Character->GetVelocity()))
	{
		int32 RestoredCellIndex = INDEX_NONE;
		FText RestoreFailureReason;
		const bool bRestored = Container->TryAddItem(
			RemovedItem,
			Slot,
			RestoredCellIndex,
			RestoreFailureReason);
		RefreshInventorySnapshot();
		SpawnedPickable->Destroy();

		if (bRestored)
		{
			OutFailureReason = FText::FromString(
				TEXT("The pickup actor could not start drop physics; the item was restored."));
		}
		else
		{
			OutFailureReason = FText::FromString(FString::Printf(
				TEXT("The pickup actor could not start drop physics, and restoring the item failed: %s"),
				*RestoreFailureReason.ToString()));
		}

		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s failed to drop item %s from %s cell %d. %s"),
			*GetNameSafe(Character),
			*GetNameSafe(RemovedItem),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*OutFailureReason.ToString());
		return false;
	}

	UE_LOG(LogLibraryInventory, Log,
		TEXT("%s dropped inventory item %s, variant '%s', from %s cell %d into the world."),
		*GetNameSafe(Character),
		*GetNameSafe(Item->GetDefinition()),
		*Item->GetVariantId().ToString(),
		*UEnum::GetValueAsString(Slot),
		CellIndex);
	return true;
}

bool ULibInventoryComponent::TryHoldItemInHands(
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason)
{
	OutFailureReason = FText::GetEmpty();
	APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner());
	UCarryComponent* CarryComponent =
		IsValid(Character) ? Character->GetCarryComponent() : nullptr;

	if (!Character
		|| !Character->HasAuthority()
		|| !IsValid(Container)
		|| !IsValid(CarryComponent)
		|| !IsValid(Character->GetHoldPoint()))
	{
		OutFailureReason = FText::FromString(
			TEXT("Hold requires an authoritative player, initialized inventory, carry component, and hold point."));
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s cannot hold slot %s cell %d: player or required component is invalid."),
			*GetNameSafe(GetOwner()),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	ULibInventoryItemInstance* Item = FindInventoryItem(Container, Slot, CellIndex);
	if (!IsValid(Item))
	{
		OutFailureReason = FText::FromString(
			TEXT("The selected inventory cell is empty or invalid."));
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s cannot hold slot %s cell %d: selected cell is empty or invalid."),
			*GetNameSafe(Character),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	APickableItemBase* SpawnedPickable = SpawnPickableFromInventoryItem(
		Character,
		Item,
		OutFailureReason);
	if (!IsValid(SpawnedPickable))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s could not hold item %s from %s cell %d. Reason: %s"),
			*GetNameSafe(Character),
			*GetNameSafe(Item->GetDefinition()),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*OutFailureReason.ToString());
		return false;
	}

	if (AActor* CurrentlyHeldActor = CarryComponent->GetHeldItem())
	{
		APickableItemBase* CurrentlyHeldPickable =
			Cast<APickableItemBase>(CurrentlyHeldActor);
		if (!IsValid(CurrentlyHeldPickable)
			|| !CurrentlyHeldPickable->DropFromHands())
		{
			SpawnedPickable->Destroy();
			OutFailureReason = FText::FromString(
				TEXT("The currently held item could not be dropped."));
			UE_LOG(LogLibraryInventory, Warning,
				TEXT("%s cannot hold item %s: currently held actor %s could not be dropped."),
				*GetNameSafe(Character),
				*GetNameSafe(Item->GetDefinition()),
				*GetNameSafe(CurrentlyHeldActor));
			return false;
		}
	}

	if (!SpawnedPickable->BeginCarry(Character->GetHoldPoint()))
	{
		SpawnedPickable->Destroy();
		OutFailureReason = FText::FromString(
			TEXT("The spawned pickup could not be attached to the player's hold point."));
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s could not begin carrying item %s from %s cell %d."),
			*GetNameSafe(Character),
			*GetNameSafe(Item->GetDefinition()),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	ULibInventoryItemInstance* RemovedItem = nullptr;
	if (!TryRemoveItem(Slot, CellIndex, RemovedItem, OutFailureReason))
	{
		SpawnedPickable->DropFromHands();
		SpawnedPickable->Destroy();
		return false;
	}

	UE_LOG(LogLibraryInventory, Log,
		TEXT("%s moved inventory item %s, variant '%s', from %s cell %d into hands."),
		*GetNameSafe(Character),
		*GetNameSafe(Item->GetDefinition()),
		*Item->GetVariantId().ToString(),
		*UEnum::GetValueAsString(Slot),
		CellIndex);
	return true;
}

bool ULibInventoryComponent::CanStoreHeldItemInCell(
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason) const
{
	const APlayerCharacter* Character =
		Cast<APlayerCharacter>(GetOwner());
	const UCarryComponent* CarryComponent =
		IsValid(Character) ? Character->GetCarryComponent() : nullptr;
	const APickableItemBase* HeldPickable = IsValid(CarryComponent)
		? Cast<APickableItemBase>(CarryComponent->GetHeldItem())
		: nullptr;

	if (!IsValid(Character)
		|| !IsValid(Container)
		|| !IsValid(HeldPickable)
		|| !IsValid(HeldPickable->GetInventoryItemDefinition()))
	{
		OutFailureReason = FText::FromString(TEXT("No storable item is being held."));
		return false;
	}

	return Container->CanStoreDefinitionInCell(
		HeldPickable->GetInventoryItemDefinition(),
		Slot,
		CellIndex,
		OutFailureReason);
}

bool ULibInventoryComponent::TryStoreHeldItemInCell(
	EInventorySlot Slot,
	int32 CellIndex,
	FText& OutFailureReason)
{
	OutFailureReason = FText::GetEmpty();
	APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner());
	UCarryComponent* CarryComponent =
		IsValid(Character) ? Character->GetCarryComponent() : nullptr;
	APickableItemBase* HeldPickable = IsValid(CarryComponent)
		? Cast<APickableItemBase>(CarryComponent->GetHeldItem())
		: nullptr;

	if (!Character || !Character->HasAuthority() || !IsValid(Container)
		|| !IsValid(HeldPickable)
		|| !IsValid(HeldPickable->GetInventoryItemDefinition()))
	{
		OutFailureReason = FText::FromString(
			TEXT("An authoritative player must be carrying a valid storable pickup."));
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot store held item in slot %s cell %d: player, inventory, held pickup, or definition is invalid."),
			*GetNameSafe(GetOwner()),
			*UEnum::GetValueAsString(Slot),
			CellIndex);
		return false;
	}

	if (!CanStoreHeldItemInCell(Slot, CellIndex, OutFailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot store held item %s in slot %s cell %d. Reason: %s"),
			*GetNameSafe(Character),
			*GetNameSafe(HeldPickable),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*OutFailureReason.ToString());
		return false;
	}

	ULibInventoryItemInstance* NewItem =
		NewObject<ULibInventoryItemInstance>(Container);
	if (!IsValid(NewItem))
	{
		OutFailureReason = FText::FromString(
			TEXT("Could not create an inventory item instance."));
		return false;
	}

	NewItem->Initialize(
		HeldPickable->GetInventoryItemDefinition(),
		HeldPickable->GetItemVariantId());
	const FString DefinitionName = GetNameSafe(
		HeldPickable->GetInventoryItemDefinition());
	const FString PickupName = GetNameSafe(HeldPickable);
	const FString VariantIdString = HeldPickable->GetItemVariantId().ToString();

	if (!Container->TryAddItemToCell(
		NewItem,
		Slot,
		CellIndex,
		OutFailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s failed to store held item %s in slot %s cell %d. Reason: %s"),
			*GetNameSafe(Character),
			*GetNameSafe(HeldPickable),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*OutFailureReason.ToString());
		return false;
	}

	if (!HeldPickable->ConsumeIntoInventory())
	{
		ULibInventoryItemInstance* RolledBackItem = nullptr;
		FText RollbackReason;
		Container->TryRemoveItem(Slot, CellIndex, RolledBackItem, RollbackReason);
		OutFailureReason = FText::FromString(
			TEXT("Could not detach the pickup from the player's hands."));
		UE_LOG(LogLibraryInventory, Error,
			TEXT("%s failed to consume held pickup %s after adding it to slot %s cell %d; inventory add rolled back (%s)."),
			*GetNameSafe(Character),
			*GetNameSafe(HeldPickable),
			*UEnum::GetValueAsString(Slot),
			CellIndex,
			*RollbackReason.ToString());
		return false;
	}

	UE_LOG(LogLibraryInventory, Log,
		TEXT("%s stored held pickup %s as item %s, variant '%s', in slot %s cell %d."),
		*GetNameSafe(Character),
		*PickupName,
		*DefinitionName,
		*VariantIdString,
		*UEnum::GetValueAsString(Slot),
		CellIndex);
	RefreshInventorySnapshot();
	return true;
}

bool ULibInventoryComponent::TryMoveItem(
    EInventorySlot FromSlot,
    int32 FromCellIndex,
    EInventorySlot ToSlot,
    int32 ToCellIndex,
    FText& OutFailureReason)
{
    if (!GetOwner())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory component has no owner.")
        );

        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("Could not move inventory item: inventory component has no owner.")
        );

        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory changes must run on the server.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not move an inventory item: request was made without authority."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!IsValid(Container))
    {
        OutFailureReason = FText::FromString(
            TEXT("Inventory has not been initialized.")
        );

        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s could not move an inventory item: inventory container is not initialized."),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    const bool bMoved = Container->TryMoveItem(
        FromSlot,
        FromCellIndex,
        ToSlot,
        ToCellIndex,
        OutFailureReason
    );

    if (!bMoved)
    {
        UE_LOG(
            LogLibraryInventory,
            Warning,
            TEXT("%s failed to move item from %s cell %d to %s cell %d. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *UEnum::GetValueAsString(FromSlot),
            FromCellIndex,
            *UEnum::GetValueAsString(ToSlot),
            ToCellIndex,
            *OutFailureReason.ToString()
        );

        return false;
    }

    UE_LOG(
        LogLibraryInventory,
        Log,
        TEXT("%s moved item from %s cell %d to %s cell %d."),
        *GetNameSafe(GetOwner()),
        *UEnum::GetValueAsString(FromSlot),
        FromCellIndex,
        *UEnum::GetValueAsString(ToSlot),
        ToCellIndex
    );

    RefreshInventorySnapshot();
    return true;
}

bool ULibInventoryComponent::CanMoveItemToCell(
	EInventorySlot FromSlot,
	int32 FromCellIndex,
	EInventorySlot ToSlot,
	int32 ToCellIndex,
	FText& OutFailureReason) const
{
	if (!IsValid(Container))
	{
		OutFailureReason = FText::FromString(TEXT("Inventory is not initialized."));
		return false;
	}
	return Container->CanMoveItemToCell(
		FromSlot,
		FromCellIndex,
		ToSlot,
		ToCellIndex,
		OutFailureReason);
}

void ULibInventoryComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ULibInventoryComponent, ReplicatedSlots, COND_OwnerOnly);
}

void ULibInventoryComponent::RefreshInventorySnapshot()
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !IsValid(Container)) return;
    Container->MakeSnapshot(ReplicatedSlots);
    GetOwner()->ForceNetUpdate();
    OnInventoryViewChanged.Broadcast();
}

void ULibInventoryComponent::OnRep_InventorySlots()
{
    if (!IsValid(Container)) Container = NewObject<ULibInventoryContainer>(this);
    Container->BuildReplica(ReplicatedSlots);
    OnInventoryViewChanged.Broadcast();
}

void ULibInventoryComponent::RequestMove(EInventorySlot From, int32 FromIndex,
    EInventorySlot To, int32 ToIndex, const FGuid& ItemId)
{
    SubmitRequest(ELibInventoryRequest::Move, From, FromIndex, To, ToIndex, ItemId);
}

void ULibInventoryComponent::RequestHold(EInventorySlot Slot, int32 Index,
    const FGuid& ItemId)
{
    SubmitRequest(ELibInventoryRequest::Hold, Slot, Index, EInventorySlot::None, INDEX_NONE, ItemId);
}

void ULibInventoryComponent::RequestDrop(EInventorySlot Slot, int32 Index,
    const FGuid& ItemId)
{
    SubmitRequest(ELibInventoryRequest::Drop, Slot, Index, EInventorySlot::None, INDEX_NONE, ItemId);
}

void ULibInventoryComponent::RequestStoreHeld(EInventorySlot Slot, int32 Index)
{
    SubmitRequest(ELibInventoryRequest::StoreHeld, Slot, Index, EInventorySlot::None, INDEX_NONE, FGuid());
}

void ULibInventoryComponent::SubmitRequest(ELibInventoryRequest Request,
    EInventorySlot From, int32 FromIndex, EInventorySlot To, int32 ToIndex,
    const FGuid& ItemId)
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn || !Pawn->IsLocallyControlled()) return;
    const int32 RequestId = ++NextRequestId;
    const APlayerCharacter* Character = Cast<APlayerCharacter>(Pawn);
    AActor* ExpectedHeldItem = Request == ELibInventoryRequest::StoreHeld
        && Character && Character->GetCarryComponent()
        ? Character->GetCarryComponent()->GetHeldItem() : nullptr;
    if (GetOwner()->HasAuthority())
        ExecuteRequest(RequestId, Request, From, FromIndex, To, ToIndex, ItemId, ExpectedHeldItem);
    else
        ServerRequestInventory(RequestId, Request, From, FromIndex, To, ToIndex, ItemId, ExpectedHeldItem);
}

void ULibInventoryComponent::ServerRequestInventory_Implementation(int32 RequestId,
    ELibInventoryRequest Request, EInventorySlot From, int32 FromIndex,
    EInventorySlot To, int32 ToIndex, FGuid ItemId, AActor* ExpectedHeldItem)
{
    ExecuteRequest(RequestId, Request, From, FromIndex, To, ToIndex, ItemId, ExpectedHeldItem);
}

void ULibInventoryComponent::ExecuteRequest(int32 RequestId, ELibInventoryRequest Request,
    EInventorySlot From, int32 FromIndex, EInventorySlot To, int32 ToIndex,
    const FGuid& ItemId, AActor* ExpectedHeldItem)
{
    if (!GetOwner() || !GetOwner()->HasAuthority()) return;
    FText Reason;
    bool bSuccess = false;
    const UInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UInteractionComponent>();
    if (Interaction && Interaction->GetBookInteractionPhase() != EBookInteractionPhase::Idle)
        Reason = NSLOCTEXT("Inventory", "BookActionBusy", "Finish the book interaction first.");
    else if (Request == ELibInventoryRequest::StoreHeld)
    {
        const APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner());
        const UCarryComponent* Carry = Character ? Character->GetCarryComponent() : nullptr;
        if (!IsValid(ExpectedHeldItem) || !Carry || Carry->GetHeldItem() != ExpectedHeldItem)
            Reason = NSLOCTEXT("Inventory", "HeldChanged", "The held item has changed.");
    }
    else
    {
        ULibInventoryItemInstance* Item = IsValid(Container)
            ? FindInventoryItem(Container, From, FromIndex) : nullptr;
        if (!IsValid(Item) || !ItemId.IsValid() || Item->GetInstanceId() != ItemId)
            Reason = NSLOCTEXT("Inventory", "ItemChanged", "The selected item has changed.");
    }
    if (Reason.IsEmpty())
    {
        switch (Request)
        {
        case ELibInventoryRequest::Move:
            bSuccess = TryMoveItem(From, FromIndex, To, ToIndex, Reason);
            break;
        case ELibInventoryRequest::Hold:
            bSuccess = TryHoldItemInHands(From, FromIndex, Reason);
            break;
        case ELibInventoryRequest::Drop:
            bSuccess = TryDropItemToWorld(From, FromIndex, Reason);
            break;
        case ELibInventoryRequest::StoreHeld:
            bSuccess = TryStoreHeldItemInCell(From, FromIndex, Reason);
            break;
        default:
            Reason = NSLOCTEXT("Inventory", "InvalidRequest", "Invalid inventory request.");
            break;
        }
    }
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (Pawn && Pawn->IsLocallyControlled())
        ReportResult(RequestId, Request, bSuccess, Reason);
    else
        ClientInventoryResult(RequestId, Request, bSuccess, Reason);
}

void ULibInventoryComponent::ClientInventoryResult_Implementation(int32 RequestId,
    ELibInventoryRequest Request, bool bSuccess, const FText& Reason)
{
    ReportResult(RequestId, Request, bSuccess, Reason);
}

void ULibInventoryComponent::ReportResult(int32 RequestId, ELibInventoryRequest Request,
    bool bSuccess, const FText& Reason)
{
    OnInventoryRequestResult.Broadcast(RequestId, bSuccess, Reason);
    if (bSuccess && Request == ELibInventoryRequest::Hold)
    {
        if (APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner()))
            Character->CloseInventoryUIAfterHold();
    }
    if (!bSuccess)
    {
        const APawn* Pawn = Cast<APawn>(GetOwner());
        APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
        ULibPlayerMessages::ShowPlayerMessage(PC, Reason.IsEmpty()
            ? NSLOCTEXT("Inventory", "RequestFailed", "Inventory request failed.") : Reason,
            ELibPlayerMessageType::Error);
    }
}
