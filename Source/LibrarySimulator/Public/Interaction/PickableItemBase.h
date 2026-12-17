// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableBase.h"
#include "PickableItemBase.generated.h"

/**
 * 
 */
UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API APickableItemBase : public AInteractableBase
{
	GENERATED_BODY()

public:
	APickableItemBase();
	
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
	void UpdateCarryTransform(const FTransform& DesiredTransform);
    bool DropFromHands();
	
protected:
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
	TObjectPtr<USceneComponent> CarryTarget = nullptr;

	bool bDroppedPhysicsActive = false;
	float TimeBelowSettleSpeed = 0.0f;
};