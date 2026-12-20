// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableBase.h"
#include "PickableItemBase.generated.h"

class ULibInventoryItemDefinition;
class ULibInventoryItemInstance;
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
	
	bool BeginCarry(USceneComponent* HoldPoint);
	bool AttachToReceiverPoint(
		USceneComponent* ReceiverHoldPoint,
		const FVector& LocationOffset,
		const FRotator& RotationOffset,
		AActor* Receiver
	);
	void UpdateCarryTransform(const FTransform& DesiredTransform);
    bool DropFromHands();
	bool DropToWorld(const FVector& InitialVelocity);
	bool InitializeFromInventoryItem(
		const ULibInventoryItemInstance* ItemInstance);
	bool ConsumeIntoInventory();

	UFUNCTION(BlueprintPure, Category = "Pickup|Inventory")
	bool ShouldAutoStoreOnPickup() const { return bAutoStoreOnPickup; }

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<ULibInventoryItemDefinition> InventoryItemDefinition = nullptr;
	
	/** Row name in InventoryItemDefinition's VariantDataTable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName ItemVariantId = NAME_None;
	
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

	bool bDroppedPhysicsActive = false;
	float TimeBelowSettleSpeed = 0.0f;
	FTransform DefaultObjectMeshRelativeTransform = FTransform::Identity;
};
