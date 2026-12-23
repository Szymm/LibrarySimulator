// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InteractionTypes.h"
#include "InteractionContext.generated.h"

class AActor;
class AInteractableBase;
class APawn;
class APickableItemBase;

USTRUCT(BlueprintType)
struct FInteractionContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<APawn> Instigator = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<AInteractableBase> Target = nullptr;

    /** Pickup currently held by the instigator, if any. */
    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<APickableItemBase> HeldItem = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    FGameplayTagContainer TargetTags;

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    float DistanceToTarget = 0.0f;
};

USTRUCT(BlueprintType)
struct FInteractionOption
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    ELibraryInteractionType InteractionType = ELibraryInteractionType::None;

    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    TObjectPtr<AActor> Subject = nullptr;

    /** False means the action is relevant but currently blocked. */
    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    bool bAvailable = false;

    /** True when a successful interaction uses the currently held item. */
    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    bool bUsesHeldItem = false;

    /** Optional reason shown when bAvailable is false. */
    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    FText FeedbackMessage;

    /** Object-specific line, e.g. "Book: Alice in Wonderland". */
    UPROPERTY(BlueprintReadWrite, Category = "Interaction")
    FText ObjectPrompt;
};
