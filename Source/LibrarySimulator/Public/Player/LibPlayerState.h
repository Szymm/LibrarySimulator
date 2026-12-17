// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "LibPlayerState.generated.h"

UENUM(BlueprintType)
enum class ELibraryPlayerRole : uint8
{
    LibraryWorker,
    Visitor
};

UCLASS()
class LIBRARYSIMULATOR_API ALibPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ALibPlayerState();
	
};