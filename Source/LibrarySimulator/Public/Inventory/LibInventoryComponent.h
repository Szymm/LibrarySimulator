// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InventoryTypes.h"
#include "Inventory/LibInventoryReplication.h"
#include "Components/ActorComponent.h"
#include "LibInventoryComponent.generated.h"

class ULibInventoryItemDefinition;
class ULibInventoryItemInstance;
class ULibInventoryContainer;
class ULibInventoryDefaultsDataAsset;

UENUM()
enum class ELibInventoryRequest : uint8
{
    Move,
    Hold,
    StoreHeld,
    Drop
};

DECLARE_MULTICAST_DELEGATE(FOnInventoryViewChanged);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnInventoryRequestResult, int32, bool, const FText&);

UCLASS(ClassGroup=(Inventory), meta=(BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API ULibInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    ULibInventoryComponent();

    FOnInventoryViewChanged OnInventoryViewChanged;
    FOnInventoryRequestResult OnInventoryRequestResult;

    // Called by local UI. The server validates the item and performs the operation.
    void RequestMove(EInventorySlot From, int32 FromIndex, EInventorySlot To,
        int32 ToIndex, const FGuid& ItemId);
    void RequestHold(EInventorySlot Slot, int32 Index, const FGuid& ItemId);
    void RequestDrop(EInventorySlot Slot, int32 Index, const FGuid& ItemId);
    void RequestStoreHeld(EInventorySlot Slot, int32 Index);

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool InitializeInventory(FText& OutFailureReason);
    
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryAddItem(
        ULibInventoryItemDefinition* Definition,
        EInventorySlot Slot,
        int32& OutCellIndex,
        FText& OutFailureReason
    );

    bool TryAddItemToAnyAllowedSlot(
        ULibInventoryItemDefinition* Definition,
        FName VariantId,
        int32& OutCellIndex,
        EInventorySlot& OutSlot,
        FText& OutFailureReason
    );

    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryRemoveItem(
        EInventorySlot Slot,
        int32 CellIndex,
        ULibInventoryItemInstance*& OutRemovedItem,
        FText& OutFailureReason
    );

    bool TryDropItemToWorld(
        EInventorySlot Slot,
        int32 CellIndex,
        FText& OutFailureReason
    );

    bool TryHoldItemInHands(
        EInventorySlot Slot,
        int32 CellIndex,
        FText& OutFailureReason
    );

    bool CanStoreHeldItemInCell(
        EInventorySlot Slot,
        int32 CellIndex,
        FText& OutFailureReason
    ) const;

    bool TryStoreHeldItemInCell(
        EInventorySlot Slot,
        int32 CellIndex,
        FText& OutFailureReason
    );
    
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool TryMoveItem(
        EInventorySlot FromSlot,
        int32 FromCellIndex,
        EInventorySlot ToSlot,
        int32 ToCellIndex,
        FText& OutFailureReason
    );

    bool CanMoveItemToCell(
        EInventorySlot FromSlot,
        int32 FromCellIndex,
        EInventorySlot ToSlot,
        int32 ToCellIndex,
        FText& OutFailureReason
    ) const;

    UFUNCTION(BlueprintPure, Category = "Inventory")
    ULibInventoryContainer* GetContainer() const { return Container; }

protected:
    UPROPERTY(ReplicatedUsing=OnRep_InventorySlots)
    TArray<FLibRepInventorySlot> ReplicatedSlots;

    UFUNCTION()
    void OnRep_InventorySlots();

    UFUNCTION(Server, Reliable)
    void ServerRequestInventory(int32 RequestId, ELibInventoryRequest Request, EInventorySlot From,
        int32 FromIndex, EInventorySlot To, int32 ToIndex, FGuid ItemId, AActor* ExpectedHeldItem);

    UFUNCTION(Client, Reliable)
    void ClientInventoryResult(int32 RequestId, ELibInventoryRequest Request, bool bSuccess, const FText& Reason);

    void SubmitRequest(ELibInventoryRequest Request, EInventorySlot From,
        int32 FromIndex, EInventorySlot To, int32 ToIndex, const FGuid& ItemId);
    void ExecuteRequest(int32 RequestId, ELibInventoryRequest Request, EInventorySlot From,
        int32 FromIndex, EInventorySlot To, int32 ToIndex, const FGuid& ItemId, AActor* ExpectedHeldItem);
    void ReportResult(int32 RequestId, ELibInventoryRequest Request, bool bSuccess, const FText& Reason);
    void RefreshInventorySnapshot();
    int32 NextRequestId = 0;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryDefaultsDataAsset> DefaultInventory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
    TObjectPtr<ULibInventoryContainer> Container;
};
