// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Character/LibraryLocomotionAnimInstance.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Books/BookBase.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractionComponent.h"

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
	// GetBaseAimRotation also supplies the replicated view pitch for remote pawns.
	const float ViewPitch = IsValid(CharacterOwner)
		? FRotator::NormalizeAxis(CharacterOwner->GetBaseAimRotation().Pitch) : 0.f;
	AimPitch = FMath::Clamp(ViewPitch, -MaxAimDown, MaxAimUp);
	AimSpineRotation = FRotator::ZeroRotator;
	if (IsValid(CharacterOwner) && CharacterOwner->GetMesh())
	{
		const FVector RightInMesh = CharacterOwner->GetMesh()->GetComponentQuat().UnrotateVector(
			CharacterOwner->GetActorRightVector()).GetSafeNormal();
		AimSpineRotation = FQuat(RightInMesh, FMath::DegreesToRadians(-AimPitch)).Rotator();
	}
	const UCarryComponent* Carry = IsValid(CharacterOwner)
		? CharacterOwner->FindComponentByClass<UCarryComponent>() : nullptr;
	bHoldingBook = Carry && Cast<ABookBase>(Carry->GetHeldItem()) != nullptr;
	BookCarryWeight = FMath::FInterpTo(BookCarryWeight, bHoldingBook ? 1.f : 0.f,
		DeltaSeconds, BookCarryBlendSpeed);
	const UInteractionComponent* Interaction = IsValid(CharacterOwner)
		? CharacterOwner->FindComponentByClass<UInteractionComponent>() : nullptr;
	const ABookBase* TargetBook = Interaction ? Interaction->GetBookActionTarget() : nullptr;
	AimYaw = 0.f;
	if (IsValid(CharacterOwner) && IsValid(TargetBook))
	{
		const FVector DirectionToBook = TargetBook->GetRightGripWorldTransform().GetLocation()
			- CharacterOwner->GetPawnViewLocation();
		const FRotator RelativeAim = (DirectionToBook.Rotation() - CharacterOwner->GetActorRotation()).GetNormalized();
		AimYaw = FMath::Clamp(RelativeAim.Yaw, -60.f, 60.f);
		AimPitch = FMath::Clamp(RelativeAim.Pitch, -MaxAimDown, MaxAimUp);
	}
	const bool bReaching = Interaction &&
		Interaction->GetBookInteractionPhase() == EBookInteractionPhase::Grabbing && IsValid(TargetBook);
	if (bReaching && CharacterOwner->GetMesh())
		RightGripComponentSpace = TargetBook->GetRightGripWorldTransform().GetRelativeTransform(
			CharacterOwner->GetMesh()->GetComponentTransform());
	RightGripAlpha = FMath::FInterpTo(RightGripAlpha, bReaching ? 1.f : 0.f, DeltaSeconds, 8.f);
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
