// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Player/LibPlayerState.h"
#include "Interaction/InteractionContext.h"
#include "Interaction/InteractionProvider.h"
#include "InteractableBase.generated.h"

class ULibInteractionBoxComponent;
class APlayerCharacter;
class USceneComponent;

UCLASS(Abstract, Blueprintable)
class LIBRARYSIMULATOR_API AInteractableBase
    : public AActor
    , public IInteractionProvider
{
    GENERATED_BODY()

public:
    AInteractableBase();

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    bool QueryInteraction(
        const FInteractionContext& Context,
        FInteractionOption& OutOption
    );

    virtual bool QueryInteraction_Implementation(
        const FInteractionContext& Context,
        FInteractionOption& OutOption
    );

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    bool CanInteract(const APlayerCharacter* InteractingCharacter) const;

    virtual bool CanInteract_Implementation(
        const APlayerCharacter* InteractingCharacter
    ) const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    void Interact(APlayerCharacter* InteractingCharacter);

    virtual void Interact_Implementation(
        APlayerCharacter* InteractingCharacter
    );

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FGameplayTag GetObjectTag() const { return ObjectTag; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FText GetObjectPrompt() const { return ObjectPrompt; }

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    FGameplayTag ObjectTag;

    /** Object-specific prompt, e.g. "Book: Alice in Wonderland". */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    FText ObjectPrompt;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    bool bIsInteractable = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    TArray<ELibraryPlayerRole> AllowedRoles;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> ObjectMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<ULibInteractionBoxComponent> LibInteractionBox;
    
};
