// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Character/LibraryLocomotionAnimInstance.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void ULibraryLocomotionAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	CharacterOwner = Cast<ACharacter>(TryGetPawnOwner());
}

void ULibraryLocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!IsValid(CharacterOwner))
	{
		CharacterOwner = Cast<ACharacter>(TryGetPawnOwner());
	}
	const UCharacterMovementComponent* Movement = IsValid(CharacterOwner)
		? CharacterOwner->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		Speed = 0.f;
		Direction = 0.f;
		VerticalVelocity = 0.f;
		bIsFalling = false;
		bIsMovingOnGround = false;
		return;
	}
	const FVector Velocity = Movement->Velocity;
	Speed = Velocity.Size2D();
	// Use the character's facing yaw. The mesh's import rotation and camera pitch
	// should not change which direction the character is moving.
	const FRotator Facing(0.0, CharacterOwner->GetActorRotation().Yaw, 0.0);
	const FVector LocalVelocity = Facing.UnrotateVector(Velocity);
	Direction = Speed > 1.f ? FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X)) : 0.f;
	VerticalVelocity = Velocity.Z;
	bIsFalling = Movement->IsFalling();
	bIsMovingOnGround = Movement->IsMovingOnGround();
}
