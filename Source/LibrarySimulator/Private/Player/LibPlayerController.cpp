// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Player/LibPlayerController.h"


ALibPlayerController::ALibPlayerController()
{
}

void ALibPlayerController::ClientShowPlayerMessage_Implementation(const FText& Text,
	ELibPlayerMessageType Type, float Duration)
{
	ULibPlayerMessages::ShowPlayerMessage(this, Text, Type, Duration);
}
