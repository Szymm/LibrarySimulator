#include "Interaction/DoorBase.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/InteractionComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
    void RefreshDoorInteractions(ADoorBase* Door)
    {
        UWorld* World = Door ? Door->GetWorld() : nullptr;
        if (!World) return;
        for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* Controller = It->Get();
            if (!Controller || !Controller->IsLocalController()) continue;
            APawn* Pawn = Controller->GetPawn();
            UInteractionComponent* Interaction = Pawn
                ? Pawn->FindComponentByClass<UInteractionComponent>() : nullptr;
            if (Interaction && Interaction->GetLookedAtTarget() == Door)
                Interaction->RefreshInteraction();
        }
    }
}

ADoorBase::ADoorBase()
{
    bReplicates = true;
}

void ADoorBase::BeginPlay()
{
    Super::BeginPlay();
    // Initial default state may not trigger a replication notification.
    OnDoorStateChanged();
}

void ADoorBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADoorBase, DoorState);
}

bool ADoorBase::IsDoorMoving() const
{
    return DoorState.State == EDoorState::OpeningFront
        || DoorState.State == EDoorState::ClosingFront
        || DoorState.State == EDoorState::OpeningBack
        || DoorState.State == EDoorState::ClosingBack;
}

float ADoorBase::GetDoorServerTime() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const AGameStateBase* GameState = World->GetGameState())
        {
            return GameState->GetServerWorldTimeSeconds();
        }
        return World->GetTimeSeconds();
    }
    return 0.f;
}

float ADoorBase::GetDoorPlaybackPosition() const
{
    switch (DoorState.State)
    {
        case EDoorState::OpenedFront:
        case EDoorState::OpenedBack:
            return 1.f;
        case EDoorState::OpeningFront:
        case EDoorState::OpeningBack:
        case EDoorState::ClosingFront:
        case EDoorState::ClosingBack:
        {
            const float Progress = FMath::Clamp(
                (GetDoorServerTime() - DoorState.MovementStartTime)
                    / FMath::Max(DoorState.MovementDuration, 0.01f), 0.f, 1.f);
            return (DoorState.State == EDoorState::ClosingFront
                || DoorState.State == EDoorState::ClosingBack) ? 1.f - Progress : Progress;
        }
        default:
            return 0.f;
    }
}

bool ADoorBase::QueryInteraction_Implementation(
    const FInteractionContext& Context, FInteractionOption& OutOption)
{
    OutOption = FInteractionOption();
    if (!IsValid(Context.Instigator) || !bIsInteractable)
    {
        return false;
    }

    OutOption.InteractionType = ELibraryInteractionType::Use;
    OutOption.bAvailable = !IsDoorMoving();
    if (!OutOption.bAvailable)
    {
        OutOption.FeedbackMessage = NSLOCTEXT("Door", "Moving", "Door is in use");
    }
    else if (DoorState.State == EDoorState::Closed && !HasRequiredKey(Context))
    {
        OutOption.bAvailable = false;
        OutOption.FeedbackMessage = NSLOCTEXT("Door", "KeyRequired", "Required key is not held");
    }
    else
    {
        OutOption.bUsesHeldItem = DoorState.State == EDoorState::Closed
            && !RequiredDoorKeyVariantId.IsNone();
    }
    return true;
}

bool ADoorBase::HasRequiredKey(const FInteractionContext& Context) const
{
    if (!RequiredDoorKeyVariantId.IsNone())
    {
        UE_LOG(LogLibraryInteraction, Verbose,
            TEXT("%s key check: required='%s', held='%s', variant='%s', authority=%d"),
            *GetNameSafe(this), *RequiredDoorKeyVariantId.ToString(),
            *GetNameSafe(Context.HeldItem),
            Context.HeldItem ? *Context.HeldItem->GetItemVariantId().ToString() : TEXT("None"),
            HasAuthority());
    }
    return RequiredDoorKeyVariantId.IsNone()
        || (IsValid(Context.HeldItem)
            && Context.HeldItem->GetItemVariantId() == RequiredDoorKeyVariantId);
}

bool ADoorBase::HandleInteraction_Implementation(
    const FInteractionContext& Context, const FInteractionOption& Option)
{
    if (!HasAuthority() || !IsValid(Context.Instigator)
        || !bIsInteractable || IsDoorMoving()
        || Option.InteractionType != ELibraryInteractionType::Use
        || (DoorState.State == EDoorState::Closed && !HasRequiredKey(Context)))
    {
        return false;
    }

    EDoorState NextState;
    switch (DoorState.State)
    {
    case EDoorState::Closed:
        // Actor local +X is the front of the door.
        NextState = FVector::DotProduct(GetActorForwardVector(),
            Context.Instigator->GetActorLocation() - GetActorLocation()) < 0.f
            ? EDoorState::OpeningBack : EDoorState::OpeningFront;
        break;
    case EDoorState::OpenedFront:
        NextState = EDoorState::ClosingFront;
        break;
    case EDoorState::OpenedBack:
        NextState = EDoorState::ClosingBack;
        break;
    default:
        return false;
    }

    DoorState.MovementStartTime = GetDoorServerTime();
    DoorState.MovementDuration = FMath::Max(MovementDuration, 0.01f);
    SetDoorState(NextState);
    GetWorldTimerManager().SetTimer(MovementTimer, this,
        &ADoorBase::FinishDoorMovement, DoorState.MovementDuration, false);
    return true;
}

void ADoorBase::SetDoorState(EDoorState NewState)
{
    FlushNetDormancy();
    DoorState.State = NewState;
    ForceNetUpdate();
    OnDoorStateChanged();
    RefreshDoorInteractions(this);
}

void ADoorBase::FinishDoorMovement()
{
    if (!HasAuthority())
    {
        return;
    }
    switch (DoorState.State)
    {
        case EDoorState::OpeningFront: SetDoorState(EDoorState::OpenedFront); break;
        case EDoorState::OpeningBack: SetDoorState(EDoorState::OpenedBack); break;
        case EDoorState::ClosingFront:
        case EDoorState::ClosingBack: SetDoorState(EDoorState::Closed); break;
    default: break;
    }
}

void ADoorBase::OnRep_DoorState()
{
    OnDoorStateChanged();
    RefreshDoorInteractions(this);
}
