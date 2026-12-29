// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/LibraryDoorBlueprintLibrary.h"

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

bool ULibraryDoorBlueprintLibrary::IsActorOnBackSideOfDoor(
	const USceneComponent* DoorPivot,
	const AActor* Actor)
{
	if (!IsValid(DoorPivot) || !IsValid(Actor))
	{
		return false;
	}

	const FVector PivotToActor =
		Actor->GetActorLocation() - DoorPivot->GetComponentLocation();
	const FVector DoorForward = DoorPivot->GetForwardVector();
	return FVector::DotProduct(DoorForward, PivotToActor) < 0.0f;
}

FRotator ULibraryDoorBlueprintLibrary::GetDoorOpenRotationFromSide(
	const USceneComponent* DoorPivot,
	const AActor* Actor,
	const float OpenAngleDegrees)
{
	const float Direction = IsActorOnBackSideOfDoor(DoorPivot, Actor)
		? 1.0f
		: -1.0f;
	return FRotator(0.0f, 0.0f, Direction * FMath::Abs(OpenAngleDegrees));
}
