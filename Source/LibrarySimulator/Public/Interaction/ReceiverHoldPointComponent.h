// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ReceiverHoldPointComponent.generated.h"

/**
 * Temporary compatibility class for existing Blueprint component references.
 * Receiver previews now use Static Mesh sockets; remove old instances from
 * Blueprint component trees before deleting this compatibility type.
 */
UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API UReceiverHoldPointComponent : public USceneComponent
{
	GENERATED_BODY()
};
