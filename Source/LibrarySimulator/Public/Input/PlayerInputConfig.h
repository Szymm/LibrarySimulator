// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputAction.h"
#include "InputTriggers.h"
#include "PlayerInputConfig.generated.h"

UENUM(BlueprintType)
enum class EPlayerInputAction : uint8
{
	None = 0,
	Move,
	Look,
	Sprint,
	Interact,
	Drop,
	OpenInventory,
	Jump
};

USTRUCT(BlueprintType)
struct FPlayerInputBinding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UInputAction> InputAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EPlayerInputAction Action = EPlayerInputAction::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ETriggerEvent TriggerEvent = ETriggerEvent::Triggered;
};
