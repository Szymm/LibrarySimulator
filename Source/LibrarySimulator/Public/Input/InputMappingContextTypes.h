// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputMappingContextTypes.generated.h"

UENUM(BlueprintType)
enum class EInputMappingContextType : uint8
{
	Gameplay,
	Menu
};