
// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "InputTriggers.h"
#include "Character/BaseCharacter.h"
#include "Input/PlayerInputConfig.h"
#include "PlayerCharacter.generated.h"

class UCameraComponent;
class UInputMappingContext;
class UPlayerInputDataAsset;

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

	virtual void PawnClientRestart() override;
	virtual void PostInitializeComponents() override;

	virtual void SetupPlayerInputComponent(
		UInputComponent* PlayerInputComponent
	) override;

	void AddInputMappingContext(
		UInputMappingContext* MappingContext,
		int32 Priority
	);

	FOnPlayerInputAction OnPlayerInputAction;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UPlayerInputDataAsset> InputData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

private:
	void HandleInputAction(
		const FInputActionValue& Value,
		EPlayerInputAction Action,
		ETriggerEvent TriggerEvent
	);

	void SetSprinting(bool bNewSprinting);
	void ApplySprintMovementSpeed() const;

	bool bIsSprinting = false;
};
