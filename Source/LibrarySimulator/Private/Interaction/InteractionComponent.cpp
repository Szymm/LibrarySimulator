// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractionComponent.h"

#include "GameFramework/Pawn.h"
#include "Interaction/InteractableBase.h"
#include "Interaction/InteractionProvider.h"

UInteractionComponent::UInteractionComponent()
{
    SetIsReplicatedByDefault(true);
}

void UInteractionComponent::SetLookedAtTarget(
    AInteractableBase* NewTarget)
{
    if (LookedAtTarget != NewTarget)
    {
        LookedAtTarget = NewTarget;
    }

    // Re-query because the same provider's available option can change.
    RefreshInteraction();
}

FInteractionContext UInteractionComponent::BuildContext(
    AInteractableBase* Provider) const
{
    FInteractionContext Context;
    Context.Instigator = Cast<APawn>(GetOwner());
    Context.Target = Provider;

    if (!IsValid(GetOwner()) || !IsValid(Provider))
    {
        return Context;
    }

    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    const FVector ViewLocation = OwnerPawn
        ? OwnerPawn->GetPawnViewLocation()
        : GetOwner()->GetActorLocation();

    FVector BoundsOrigin;
    FVector BoundsExtent;
    Provider->GetActorBounds(true, BoundsOrigin, BoundsExtent);

    const FBox TargetBounds(
        BoundsOrigin - BoundsExtent,
        BoundsOrigin + BoundsExtent
    );

    const FVector ClosestPoint(
        FMath::Clamp(
            ViewLocation.X,
            TargetBounds.Min.X,
            TargetBounds.Max.X
        ),
        FMath::Clamp(
            ViewLocation.Y,
            TargetBounds.Min.Y,
            TargetBounds.Max.Y
        ),
        FMath::Clamp(
            ViewLocation.Z,
            TargetBounds.Min.Z,
            TargetBounds.Max.Z
        )
    );

    Context.DistanceToTarget =
        FVector::Distance(ViewLocation, ClosestPoint);

    const FGameplayTag TargetTag = Provider->GetObjectTag();
    if (TargetTag.IsValid())
    {
        Context.TargetTags.AddTag(TargetTag);
    }

    return Context;
}

void UInteractionComponent::RefreshInteraction()
{
    bHasCurrentOption = false;
    CurrentOption = FInteractionOption();

    if (!IsValid(LookedAtTarget))
    {
        OnInteractionChanged.Broadcast(
            false,
            nullptr,
            CurrentOption
        );
        return;
    }

    if (LookedAtTarget->GetClass()->ImplementsInterface(
            UInteractionProvider::StaticClass()))
    {
        const FInteractionContext Context =
            BuildContext(LookedAtTarget);

        if (Context.DistanceToTarget <= InteractionRange)
        {
            FInteractionOption Candidate;

            const bool bHasCandidate =
                IInteractionProvider::Execute_QueryInteraction(
                    LookedAtTarget,
                    Context,
                    Candidate
                );

            if (bHasCandidate
                && Candidate.InteractionType
                    != ELibraryInteractionType::None)
            {
                if (Candidate.ObjectPrompt.IsEmpty())
                {
                    Candidate.ObjectPrompt =
                        LookedAtTarget->GetObjectPrompt();
                }

                CurrentOption = Candidate;
                bHasCurrentOption = true;
            }
        }
    }

    OnInteractionChanged.Broadcast(
        true,
        LookedAtTarget,
        CurrentOption
    );
}

void UInteractionComponent::RequestCurrentInteraction()
{
    if (!bHasCurrentOption
        || !CurrentOption.bAvailable
        || !IsValid(LookedAtTarget))
    {
        return;
    }

    RequestObjectInteraction(LookedAtTarget, CurrentOption);
}

void UInteractionComponent::RequestObjectInteraction(
    AInteractableBase* Provider,
    const FInteractionOption& Option)
{
    if (!IsValid(Provider)
        || Option.InteractionType == ELibraryInteractionType::None)
    {
        return;
    }

    ServerRequestObjectInteraction(
        Provider,
        Option.InteractionType,
        Option.Subject
    );
}

void UInteractionComponent::ServerRequestObjectInteraction_Implementation(
    AInteractableBase* Provider,
    ELibraryInteractionType RequestedAction,
    AActor* RequestedSubject)
{
    if (!IsValid(Provider)
        || RequestedAction == ELibraryInteractionType::None
        || !Provider->GetClass()->ImplementsInterface(
            UInteractionProvider::StaticClass()))
    {
        return;
    }

    const FInteractionContext Context = BuildContext(Provider);

    FInteractionOption ServerOption;
    const bool bHasOption =
        IInteractionProvider::Execute_QueryInteraction(
            Provider,
            Context,
            ServerOption
        );

    if (!bHasOption
        || !ServerOption.bAvailable
        || ServerOption.InteractionType != RequestedAction
        || ServerOption.Subject != RequestedSubject)
    {
        return;
    }

    IInteractionProvider::Execute_HandleInteraction(
        Provider,
        Context,
        ServerOption
    );
}