// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LibraryDoorBlueprintLibrary.generated.h"

class AActor;
class USceneComponent;

/** Blueprint helpers for choosing a door's swing direction from the player's side. */
UCLASS()
class LIBRARYSIMULATOR_API ULibraryDoorBlueprintLibrary
	: public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Returns true when the actor is on the back side of the door pivot.
	 * The pivot's local +X axis defines the front side.
	 */
	UFUNCTION(BlueprintPure, Category = "Interaction|Door")
	static bool IsActorOnBackSideOfDoor(
		const USceneComponent* DoorPivot,
		const AActor* Actor);

	/**
	 * Returns a local relative rotation for the door's open endpoint.
	 * Front side returns -OpenAngleDegrees; back side returns +OpenAngleDegrees.
	 */
	UFUNCTION(BlueprintPure, Category = "Interaction|Door")
	static FRotator GetDoorOpenRotationFromSide(
		const USceneComponent* DoorPivot,
		const AActor* Actor,
		float OpenAngleDegrees = 90.0f);
};
