// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interaction/InteractionContext.h"
#include "InteractionProvider.generated.h"

UINTERFACE(BlueprintType)
class LIBRARYSIMULATOR_API UInteractionProvider : public UInterface
{
    GENERATED_BODY()
};

class LIBRARYSIMULATOR_API IInteractionProvider
{
    GENERATED_BODY()

public:
    /**
     * Return true if this target has a relevant interaction to present.
     * bAvailable and FeedbackMessage describe whether it can be performed now.
     * This query must not change gameplay state.
     */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    bool QueryInteraction(
        const FInteractionContext& Context,
        FInteractionOption& OutOption
    );
    
    /**
    * Execute an interaction after the server has re-queried and validated it.
    */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    bool HandleInteraction(
        const FInteractionContext& Context,
        const FInteractionOption& Option
    );
};