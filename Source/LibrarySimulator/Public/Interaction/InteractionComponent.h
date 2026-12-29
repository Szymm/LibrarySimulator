// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interaction/InteractionContext.h"
#include "InteractionComponent.generated.h"

class AActor;
class AInteractableBase;
class APickableItemBase;
class ABookBase;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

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
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void SetLookedAtTarget(AInteractableBase* NewTarget);

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void RefreshInteraction();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool HasCurrentOption() const { return bHasCurrentOption; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FInteractionOption GetCurrentOption() const { return CurrentOption; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    AInteractableBase* GetLookedAtTarget() const { return LookedAtTarget.Get(); }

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
    void UpdateReceiverHoldPreview();
    void UpdateShelfFocus();
    void UpdateLocalOutline();
    void SetLocalOutline(const FVector& Center, const FVector& Extent, const FQuat& Rotation, bool bAllowed);
    void HideLocalOutline();
    TWeakObjectPtr<ABookBase> FocusedBook;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> OutlineEdges;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> YellowOutline;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> RedOutline;
    UPROPERTY()
    TObjectPtr<UStaticMesh> OutlineCube;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> OutlineMaterial;

    UFUNCTION(Server, Reliable)
    void ServerSetReceiverHoldPreview(
        AInteractableBase* Provider
    );

    bool bWasWithinInteractionRange = false;
    float LastShelfRefreshTime = -1.f;

    UPROPERTY()
    TObjectPtr<AInteractableBase> LastPreviewProvider = nullptr;

    UPROPERTY()
    TObjectPtr<APickableItemBase> LastPreviewItem = nullptr;

    UPROPERTY()
    TObjectPtr<APickableItemBase> ServerPreviewItem = nullptr;
};
