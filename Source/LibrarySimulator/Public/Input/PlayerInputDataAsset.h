// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InputMappingContext.h"
#include "InputMappingContextTypes.h"
#include "PlayerInputConfig.h"
#include "PlayerInputDataAsset.generated.h"

UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API UPlayerInputDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UInputMappingContext* GetMappingContext(EInputMappingContextType Type) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TMap<EInputMappingContextType, TObjectPtr<UInputMappingContext>> MappingContexts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TArray<FPlayerInputBinding> InputBindings;
};