
// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "InputTriggers.h"
#include "Character/BaseCharacter.h"
#include "Input/PlayerInputConfig.h"
#include "PlayerCharacter.generated.h"

class ULibInventoryComponent;
class ULibInventoryScreenWidget;
class UCarryComponent;
class UCameraComponent;
class USkeletalMeshComponent;
class UAnimMontage;
class UInputMappingContext;
class UPlayerInputDataAsset;
class UInteractionComponent;

DECLARE_MULTICAST_DELEGATE_ThreeParams(
	FOnPlayerInputAction,
	EPlayerInputAction,
	ETriggerEvent,
	const FInputActionValue&
);

UCLASS()
class LIBRARYSIMULATOR_API APlayerCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();
	
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void PawnClientRestart() override;
	virtual void PostInitializeComponents() override;

	virtual void SetupPlayerInputComponent(
		UInputComponent* PlayerInputComponent
	) override;

	void AddInputMappingContext(
		UInputMappingContext* MappingContext,
		int32 Priority
	);
	
	UCarryComponent* GetCarryComponent() const;
	
	UInteractionComponent* GetInteractionComponent() const;
	ULibInventoryComponent* GetInventoryComponent() const;
	void CloseInventoryUIAfterHold();
	void PlayBookReachAnimation();

	FOnPlayerInputAction OnPlayerInputAction;
	
	USceneComponent* GetHoldPoint() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|First Person")
	TObjectPtr<USkeletalMeshComponent> FirstPersonMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation|Book")
	TObjectPtr<UAnimMontage> BookReachMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Inventory")
	TSubclassOf<ULibInventoryScreenWidget> InventoryScreenWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<ULibInventoryScreenWidget> InventoryScreenWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Carry")
	TObjectPtr<UCarryComponent> CarryComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<ULibInventoryComponent> InventoryComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<USceneComponent> HoldPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UPlayerInputDataAsset> InputData;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction",
		meta = (ClampMin = "0.0"))
	float FocusTraceDistance = 500.0f;

private:
	void HandleInputAction(
		const FInputActionValue& Value,
		EPlayerInputAction Action,
		ETriggerEvent TriggerEvent
	);
	
	void UpdateInteractionTrace();
	void ToggleInventoryUI();
	void OpenInventoryUI();
	void CloseInventoryUI();

	void SetSprinting(bool bNewSprinting);
	void ApplySprintMovementSpeed() const;

	bool bIsSprinting = false;
	bool bIsInventoryOpen = false;
};
