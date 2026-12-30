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

	/** Visual layer input, derived from the replicated held actor on each machine. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Book")
	bool bHoldingBook = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Book")
	float BookCarryWeight = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Book", meta=(ClampMin="0.0"))
	float BookCarryBlendSpeed = 8.f;

	/** View pitch relative to the character, in signed degrees. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Aim")
	float AimPitch = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Aim")
	float AimYaw = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Aim", meta=(ClampMin="0.0"))
	float MaxAimUp = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Aim", meta=(ClampMin="0.0"))
	float MaxAimDown = 65.f;

	/** Additive rotation in mesh component space for the upper spine. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Aim")
	FRotator AimSpineRotation = FRotator::ZeroRotator;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Book|IK")
	FTransform RightGripComponentSpace = FTransform::Identity;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Book|IK")
	float RightGripAlpha = 0.f;
};
