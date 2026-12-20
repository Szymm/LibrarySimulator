// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interaction/InteractionContext.h"
#include "InteractionComponent.generated.h"

class AActor;
class AInteractableBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
    FOnInteractionChanged,
    bool, bHasTarget,
    AInteractableBase*, Provider,
    const FInteractionOption&, Option
);

UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API UInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInteractionComponent();

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void SetLookedAtTarget(AInteractableBase* NewTarget);

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void RefreshInteraction();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool HasCurrentOption() const { return bHasCurrentOption; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FInteractionOption GetCurrentOption() const { return CurrentOption; }

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void RequestCurrentInteraction();

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void RequestObjectInteraction(
        AInteractableBase* Provider,
        const FInteractionOption& Option
    );

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionChanged OnInteractionChanged;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction",
        meta = (ClampMin = "0.0"))
    float InteractionRange = 150.0f;

    UPROPERTY()
    TObjectPtr<AInteractableBase> LookedAtTarget = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    bool bHasCurrentOption = false;

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    FInteractionOption CurrentOption;

    FInteractionContext BuildContext(
        AInteractableBase* Provider
    ) const;

    UFUNCTION(Server, Reliable)
    void ServerRequestObjectInteraction(
        AInteractableBase* Provider,
        ELibraryInteractionType RequestedAction,
        AActor* RequestedSubject
    );

    UFUNCTION(Client, Reliable)
    void ClientRefreshInteraction();
    
private:
    bool bWasWithinInteractionRange = false;
};
