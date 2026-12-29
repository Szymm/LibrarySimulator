// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableBase.h"
#include "PickableItemBase.generated.h"

class ULibInventoryItemDefinition;
class ULibInventoryItemInstance;
class UStaticMeshComponent;
/**
 * 
 */
UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API APickableItemBase : public AInteractableBase
{
	GENERATED_BODY()

public:
	APickableItemBase();
	virtual void BeginPlay() override;
	
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	virtual bool QueryInteraction_Implementation(
		const FInteractionContext& Context,
		FInteractionOption& OutOption
	) override;
	
	virtual bool HandleInteraction_Implementation(
		const FInteractionContext& Context,
		const FInteractionOption& Option
	) override;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Pickup")
	bool CanBePickedUp(APlayerCharacter* Character) const;

	virtual bool CanBePickedUp_Implementation(
		APlayerCharacter* Character
	) const;
	
	virtual bool BeginCarry(USceneComponent* HoldPoint);
	bool BeginReceiverHoldPreview(
		UStaticMeshComponent* ReceiverMesh,
		FName SocketName
	);
	void EndReceiverHoldPreview();
	bool IsInReceiverHoldPreview() const { return bReceiverHoldPreviewActive; }
	void UpdateCarryTransform(const FTransform& DesiredTransform);
    bool DropFromHands();
	virtual bool DropToWorld(const FVector& InitialVelocity);
	virtual bool InitializeFromInventoryItem(
		const ULibInventoryItemInstance* ItemInstance);
	bool ConsumeIntoInventory();

	UFUNCTION(BlueprintPure, Category = "Pickup|Inventory")
	bool ShouldAutoStoreOnPickup() const { return bAutoStoreOnPickup; }

	UFUNCTION(BlueprintPure, Category="Pickup|Interaction")
	bool IsInteractionAllowedWhileHeld(ELibraryInteractionType Action) const;

	UFUNCTION(BlueprintCallable, Category = "Pickup|Interaction")
	bool CompleteSuccessfulUse();

	UFUNCTION(BlueprintPure, Category = "Pickup|Inventory")
	ULibInventoryItemDefinition* GetInventoryItemDefinition() const
	{
		return InventoryItemDefinition;
	}

	UFUNCTION(BlueprintPure, Category = "Pickup|Inventory")
	FName GetItemVariantId() const
	{
		return ItemVariantId;
	}
	
protected:
	/** When enabled, only actions in AllowedActionsWhileHeld are offered. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Pickup|Interaction")
	bool bRestrictActionsWhileHeld = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Pickup|Interaction", meta=(EditCondition="bRestrictActionsWhileHeld"))
	TArray<ELibraryInteractionType> AllowedActionsWhileHeld;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Inventory")
	bool bAutoStoreOnPickup = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Interaction")
	bool bReturnToInventoryAfterUse = true;

	/** Offset from CarryTarget, expressed in the target component's local space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Carry")
	FVector CarryLocationOffset = FVector::ZeroVector;

	/** Rotation offset from CarryTarget, expressed in the target component's local space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Carry")
	FRotator CarryRotationOffset = FRotator::ZeroRotator;

	FTransform GetDesiredCarryTransform() const;
	FTransform GetDesiredReceiverPreviewTransform() const;

	UPROPERTY(EditDefaultsOnly, ReplicatedUsing=OnRep_ItemIdentity, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<ULibInventoryItemDefinition> InventoryItemDefinition = nullptr;
	
	/** Row name in InventoryItemDefinition's VariantDataTable. */
	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_ItemIdentity, BlueprintReadOnly, Category = "Inventory")
	FName ItemVariantId = NAME_None;

	UFUNCTION()
	virtual void OnRep_ItemIdentity();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Drop",
		meta = (ClampMin = "0.0"))
	float MaxCarryDistance = 250.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Drop",
		meta = (ClampMin = "0.0"))
	float SettleLinearSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Drop",
		meta = (ClampMin = "0.0"))
	float SettleAngularSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Drop",
		meta = (ClampMin = "0.0"))
	float SettleDuration = 0.4f;
	
	UPROPERTY()
	TObjectPtr<USceneComponent> 
	CarryTarget = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ReceiverPreviewMesh = nullptr;
	FName ReceiverPreviewSocketName = NAME_None;
	bool bReceiverHoldPreviewActive = false;

	bool bDroppedPhysicsActive = false;
	bool bCarryDestinationBlocked = false;
	TWeakObjectPtr<UPrimitiveComponent> LastCarryBlocker;
	float TimeBelowSettleSpeed = 0.0f;
	FTransform DefaultObjectMeshRelativeTransform = FTransform::Identity;
};
