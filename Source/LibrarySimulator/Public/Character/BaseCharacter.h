
// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "BaseCharacter.generated.h"

class UBaseAttributeSet;
class UAbilitySystemComponent;
class UCharacterMovementDataAsset;
class UAnimationAsset;

UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API ABaseCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;

	const UCharacterMovementDataAsset* GetMovementData() const;

protected:
	virtual void PostInitializeComponents() override;

	void InitializeAbilityActorInfo();
	void ApplyMovementConfiguration() const;

	UPROPERTY()
	TObjectPtr<UBaseAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character|Configuration")
	TObjectPtr<UCharacterMovementDataAsset> MovementData;

	// Temporary pose source until the locomotion Animation Blueprint is connected.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Setup")
	TObjectPtr<UAnimationAsset> InitialBodyAnimation;
};
