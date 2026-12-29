// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LibraryLocomotionAnimInstance.generated.h"

class ACharacter;

UCLASS(Transient, Blueprintable)
class LIBRARYSIMULATOR_API ULibraryLocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	TObjectPtr<ACharacter> CharacterOwner;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	float Speed = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	float Direction = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	float VerticalVelocity = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	bool bIsFalling = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
	bool bIsMovingOnGround = false;
};
