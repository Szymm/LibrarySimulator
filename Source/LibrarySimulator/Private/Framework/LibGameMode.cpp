// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Framework/LibGameMode.h"
#include "Character/PlayerCharacter.h"
#include "Framework/LibGameState.h"
#include "Player/LibPlayerController.h"

ALibGameMode::ALibGameMode()
{
    DefaultPawnClass = APlayerCharacter::StaticClass();
    PlayerControllerClass = ALibPlayerController::StaticClass();
    GameStateClass = ALibGameState::StaticClass();
}
