// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UI/LibPlayerMessages.h"
#include "LibPlayerController.generated.h"

UCLASS()
class LIBRARYSIMULATOR_API ALibPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ALibPlayerController();

	UFUNCTION(Client, Reliable)
	void ClientShowPlayerMessage(const FText& Text, ELibPlayerMessageType Type, float Duration);
};
