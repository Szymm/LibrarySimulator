// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LibraryDeveloperSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Library Simulator"))
class LIBRARYSIMULATOR_API ULibraryDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const ULibraryDeveloperSettings* Get();
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.0"))
	float InteractionRange = 250.0f;
};