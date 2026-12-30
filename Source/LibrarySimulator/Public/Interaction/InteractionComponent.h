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
class ABookshelfBase;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EBookInteractionPhase : uint8
{
    Idle,
    Grabbing,
    Placing
};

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

    UFUNCTION(BlueprintPure, Category="Interaction|Books")
    EBookInteractionPhase GetBookInteractionPhase() const { return BookPhase; }
    ABookBase* GetBookActionTarget() const { return BookActionTarget; }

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
    /** Server gameplay timing. Match these to the interaction animation when integrating it. */
    UPROPERTY(EditDefaultsOnly, Category="Interaction|Books", meta=(ClampMin="0.05"))
    float BookActionDuration = 1.f;
    UPROPERTY(EditDefaultsOnly, Category="Interaction|Books", meta=(ClampMin="0.05", ClampMax="0.95"))
    float BookCommitFraction = 0.6f;
    UPROPERTY(ReplicatedUsing=OnRep_BookPhase, BlueprintReadOnly, Category="Interaction|Books", meta=(AllowPrivateAccess="true"))
    EBookInteractionPhase BookPhase = EBookInteractionPhase::Idle;
    UPROPERTY(Replicated)
    TObjectPtr<ABookBase> BookActionTarget = nullptr;
    UFUNCTION()
    void OnRep_BookPhase();
    FGuid BookOperation;
    TWeakObjectPtr<ABookBase> PendingBook;
    TWeakObjectPtr<ABookshelfBase> PendingShelf;
    FTimerHandle BookCommitTimer;
    FTimerHandle BookFinishTimer;
    bool BeginBookAction(AInteractableBase* Provider, const FInteractionContext& Context,
        ELibraryInteractionType Action);
    void CommitBookAction();
    void FinishBookAction();
    void CancelBookAction();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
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
