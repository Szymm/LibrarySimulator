// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractionComponent.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UI/LibPlayerMessages.h"
#include "Books/BookBase.h"
#include "Books/BookshelfBase.h"
#include "Character/PlayerCharacter.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractableBase.h"
#include "Interaction/InteractionProvider.h"
#include "Interaction/PickableItemBase.h"
#include "Logging/LibraryLogCategories.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    void ShowInteractionError(const UActorComponent* Component, const FText& Reason)
    {
        const APawn* Pawn = Component ? Cast<APawn>(Component->GetOwner()) : nullptr;
        if (APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr)
            ULibPlayerMessages::ShowPlayerMessage(PC, Reason, ELibPlayerMessageType::Error);
    }
}

UInteractionComponent::UInteractionComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/UI/Interactions/M_InteractionOutline.M_InteractionOutline"));
    OutlineCube = Cube.Object;
    OutlineMaterial = Material.Object;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (Pawn && Pawn->IsLocallyControlled()) UpdateLocalOutline();
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetOwner() && GetOwner()->HasAuthority()) CancelBookAction();
    for (UStaticMeshComponent* Edge : OutlineEdges) if (IsValid(Edge)) Edge->DestroyComponent();
    OutlineEdges.Reset();
    Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UInteractionComponent, BookPhase);
    DOREPLIFETIME(UInteractionComponent, BookActionTarget);
}

void UInteractionComponent::OnRep_BookPhase()
{
    if (BookPhase == EBookInteractionPhase::Idle) return;
    if (APlayerCharacter* Character = Cast<APlayerCharacter>(GetOwner()))
        Character->PlayBookReachAnimation();
}

bool UInteractionComponent::BeginBookAction(AInteractableBase* Provider,
    const FInteractionContext& Context, ELibraryInteractionType Action)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || BookPhase != EBookInteractionPhase::Idle)
        return false;
    const FGuid Operation = FGuid::NewGuid();
    ABookBase* Book = Cast<ABookBase>(Provider);
    ABookshelfBase* Shelf = Cast<ABookshelfBase>(Provider);
    if (Action == ELibraryInteractionType::PickUp && Book)
    {
        if (Context.HeldItem || !Book->TryReservePickup(Operation)) return false;
        BookPhase = EBookInteractionPhase::Grabbing;
    }
    else if (Action == ELibraryInteractionType::Place && Shelf)
    {
        Book = Cast<ABookBase>(Context.HeldItem);
        if (!Book || !Shelf->ReservePlacement(Context, Operation)) return false;
        BookPhase = EBookInteractionPhase::Placing;
    }
    else return false;

    BookOperation = Operation;
    PendingBook = Book;
    BookActionTarget = Book;
    PendingShelf = Shelf;
    OnRep_BookPhase();
    const float Duration = FMath::Max(0.05f, BookActionDuration);
    GetWorld()->GetTimerManager().SetTimer(BookCommitTimer, this,
        &UInteractionComponent::CommitBookAction,
        Duration * FMath::Clamp(BookCommitFraction, 0.05f, 0.95f), false);
    GetWorld()->GetTimerManager().SetTimer(BookFinishTimer, this,
        &UInteractionComponent::FinishBookAction, Duration, false);
    GetOwner()->ForceNetUpdate();
    return true;
}

void UInteractionComponent::CommitBookAction()
{
    ABookBase* Book = PendingBook.Get();
    ABookshelfBase* Shelf = PendingShelf.Get();
    bool bCommitted = false;
    if (Book && BookPhase == EBookInteractionPhase::Grabbing &&
        Book->OwnsPickupReservation(BookOperation))
    {
        const FInteractionContext Context = BuildContext(Book);
        if (!Context.HeldItem && Context.DistanceToTarget <= InteractionRange)
        {
            FInteractionOption Option;
            if (IInteractionProvider::Execute_QueryInteraction(Book, Context, Option) &&
                Option.bAvailable && Option.InteractionType == ELibraryInteractionType::PickUp)
                bCommitted = IInteractionProvider::Execute_HandleInteraction(Book, Context, Option);
        }
        Book->ReleasePickupReservation(BookOperation);
    }
    else if (Book && Shelf && BookPhase == EBookInteractionPhase::Placing)
    {
        const FInteractionContext Context = BuildContext(Shelf);
        if (Context.DistanceToTarget <= InteractionRange)
            bCommitted = Shelf->CommitPlacement(Context, BookOperation);
        Shelf->ReleasePlacement(BookOperation);
    }
    if (!bCommitted)
    {
        UE_LOG(LogLibraryInteraction, Warning, TEXT("%s book action canceled before commit."),
            *GetNameSafe(GetOwner()));
        ShowInteractionError(this, NSLOCTEXT("BookInteraction", "Canceled", "Book interaction canceled."));
        CancelBookAction();
    }
}

void UInteractionComponent::FinishBookAction()
{
    CancelBookAction();
}

void UInteractionComponent::CancelBookAction()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(BookCommitTimer);
        World->GetTimerManager().ClearTimer(BookFinishTimer);
    }
    if (ABookBase* Book = PendingBook.Get()) Book->ReleasePickupReservation(BookOperation);
    if (ABookshelfBase* Shelf = PendingShelf.Get()) Shelf->ReleasePlacement(BookOperation);
    PendingBook.Reset();
    BookActionTarget = nullptr;
    PendingShelf.Reset();
    BookOperation.Invalidate();
    BookPhase = EBookInteractionPhase::Idle;
    if (GetOwner()) GetOwner()->ForceNetUpdate();
}

void UInteractionComponent::HideLocalOutline()
{
    for (UStaticMeshComponent* Edge : OutlineEdges) if (Edge->IsVisible()) Edge->SetVisibility(false);
}

void UInteractionComponent::SetLocalOutline(const FVector& Center, const FVector& Extent, const FQuat& Rotation, bool bAllowed)
{
    if (!GetOwner() || !GetOwner()->GetRootComponent() || !OutlineCube || !OutlineMaterial) return;
    if (!YellowOutline || !RedOutline)
    {
        YellowOutline = UMaterialInstanceDynamic::Create(OutlineMaterial, this);
        RedOutline = UMaterialInstanceDynamic::Create(OutlineMaterial, this);
        YellowOutline->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.f, .75f, 0.f));
        RedOutline->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.f, .015f, .01f));
    }
    while (OutlineEdges.Num() < 12)
    {
        UStaticMeshComponent* Edge = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
        Edge->SetupAttachment(GetOwner()->GetRootComponent());
        Edge->SetStaticMesh(OutlineCube);
        Edge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Edge->SetCastShadow(false);
        Edge->SetVisibility(false);
        Edge->RegisterComponent();
        OutlineEdges.Add(Edge);
    }
    int32 Index = 0;
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        for (int32 Corner = 0; Corner < 8; ++Corner)
        {
            if (Corner & (1 << Axis)) continue;
            FVector A((Corner & 1) ? Extent.X : -Extent.X,
                (Corner & 2) ? Extent.Y : -Extent.Y, (Corner & 4) ? Extent.Z : -Extent.Z);
            FVector B = A;
            B[Axis] = Extent[Axis];
            const FVector Direction = Rotation.RotateVector(B - A);
            const FVector Mid = Center + Rotation.RotateVector((A + B) * .5f);
            UStaticMeshComponent* Edge = OutlineEdges[Index++];
            Edge->SetMaterial(0, bAllowed ? YellowOutline : RedOutline);
            Edge->SetWorldLocationAndRotation(Mid, FQuat::FindBetweenNormals(FVector::ForwardVector, Direction.GetSafeNormal()));
            Edge->SetWorldScale3D(FVector(Direction.Size() / 100.f, .006f, .006f));
            Edge->SetVisibility(true);
        }
    }
}

void UInteractionComponent::UpdateLocalOutline()
{
    FVector Center, Extent;
    FQuat Rotation;
    if (FocusedBook.IsValid() && FocusedBook->GetShelfFocusOutline(Center, Extent, Rotation))
    {
        SetLocalOutline(Center, Extent, Rotation, true);
        return;
    }
    if (ABookshelfBase* Shelf = Cast<ABookshelfBase>(LookedAtTarget.Get()))
    {
        const FInteractionContext Context = BuildContext(Shelf);
        bool bAllowed = false;
        if (Context.DistanceToTarget <= InteractionRange && Shelf->GetPlacementOutline(Context, Center, Extent, Rotation, bAllowed))
        {
            SetLocalOutline(Center, Extent, Rotation, bAllowed);
            return;
        }
    }
    HideLocalOutline();
}

void UInteractionComponent::UpdateShelfFocus()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn || !Pawn->IsLocallyControlled()) return;
    ABookBase* Next = bHasCurrentOption && CurrentOption.bAvailable
        && CurrentOption.InteractionType == ELibraryInteractionType::PickUp
        ? Cast<ABookBase>(LookedAtTarget.Get()) : nullptr;
    if (FocusedBook.Get() == Next) return;
    if (FocusedBook.IsValid()) FocusedBook->SetShelfFocused(false);
    FocusedBook = Next;
    if (Next) Next->SetShelfFocused(true);
}

void UInteractionComponent::SetLookedAtTarget(
    AInteractableBase* NewTarget)
{
    const bool bTargetChanged = LookedAtTarget != NewTarget;

    if (bTargetChanged)
    {
        if (IsValid(NewTarget))
        {
            UE_LOG(
                LogLibraryInteraction,
                Log,
                TEXT("%s started looking at %s."),
                *GetNameSafe(GetOwner()),
                *GetNameSafe(NewTarget)
            );
        }
        else if (IsValid(LookedAtTarget))
        {
            UE_LOG(
                LogLibraryInteraction,
                Log,
                TEXT("%s stopped looking at %s."),
                *GetNameSafe(GetOwner()),
                *GetNameSafe(LookedAtTarget)
            );
        }

        
        LookedAtTarget = NewTarget;
        RefreshInteraction();
        return;
    }

    if (!IsValid(LookedAtTarget))
    {
        UpdateReceiverHoldPreview();
        return;
    }

    // The target can remain the same while the player crosses the range
    // boundary. Re-query only on that transition, not on every trace tick.
    const bool bIsCurrentlyWithinRange =
        BuildContext(LookedAtTarget).DistanceToTarget <= InteractionRange;

    const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bRefreshShelf = bIsCurrentlyWithinRange && Cast<ABookshelfBase>(LookedAtTarget.Get())
        && Now - LastShelfRefreshTime >= 0.15f;
    if (bIsCurrentlyWithinRange != bWasWithinInteractionRange || bRefreshShelf)
    {
        if (bRefreshShelf) LastShelfRefreshTime = Now;
        RefreshInteraction();
    }

    UpdateReceiverHoldPreview();
}

FInteractionContext UInteractionComponent::BuildContext(
    AInteractableBase* Provider) const
{
    FInteractionContext Context;
    Context.Instigator = Cast<APawn>(GetOwner());
    Context.Target = Provider;

    if (const APawn* InstigatorPawn = Context.Instigator)
    {
        if (const UCarryComponent* CarryComponent =
            InstigatorPawn->FindComponentByClass<UCarryComponent>())
        {
            Context.HeldItem = Cast<APickableItemBase>(
                CarryComponent->GetHeldItem());
        }
    }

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
        bWasWithinInteractionRange = false;
        UpdateShelfFocus();
        OnInteractionChanged.Broadcast(
            false,
            nullptr,
            CurrentOption
        );
        UpdateReceiverHoldPreview();
        return;
    }

    if (LookedAtTarget->GetClass()->ImplementsInterface(
            UInteractionProvider::StaticClass()))
    {
        const FInteractionContext Context =
            BuildContext(LookedAtTarget);

        const bool bIsWithinRange =
            Context.DistanceToTarget <= InteractionRange;
        if (bIsWithinRange != bWasWithinInteractionRange)
        {
            UE_LOG(
                LogLibraryInteraction,
                Log,
                TEXT("%s %s interaction range of %s. Distance: %.1f, range: %.1f."),
                *GetNameSafe(GetOwner()),
                bIsWithinRange ? TEXT("entered") : TEXT("left"),
                *GetNameSafe(LookedAtTarget),
                Context.DistanceToTarget,
                InteractionRange
            );

            bWasWithinInteractionRange = bIsWithinRange;
        }
        
        if (Context.DistanceToTarget <= InteractionRange)
        {
            FInteractionOption Candidate;

            const bool bHasCandidate =
                IInteractionProvider::Execute_QueryInteraction(
                    LookedAtTarget,
                    Context,
                    Candidate
                );

            // Apply the held item's policy before exposing the target or its prompt.
            if (bHasCandidate && Context.HeldItem &&
                !Context.HeldItem->IsInteractionAllowedWhileHeld(Candidate.InteractionType))
            {
                UpdateShelfFocus();
                OnInteractionChanged.Broadcast(false, nullptr, FInteractionOption());
                UpdateReceiverHoldPreview();
                return;
            }

            if (!bHasCandidate)
            {
                UE_LOG(
                    LogLibraryInteraction,
                    Warning,
                    TEXT("%s: provider %s returned no interaction option."),
                    *GetNameSafe(GetOwner()),
                    *GetNameSafe(LookedAtTarget)
                );
            }
            else if (Candidate.InteractionType == ELibraryInteractionType::None)
            {
                UE_LOG(
                    LogLibraryInteraction,
                    Warning,
                    TEXT("%s: provider %s returned interaction type None."),
                    *GetNameSafe(GetOwner()),
                    *GetNameSafe(LookedAtTarget)
                );
            }
            else if (!Candidate.bAvailable)
            {
                UE_LOG(
                    LogLibraryInteraction,
                    Warning,
                    TEXT("%s: interaction %s on %s is unavailable. Reason: %s"),
                    *GetNameSafe(GetOwner()),
                    *UEnum::GetValueAsString(Candidate.InteractionType),
                    *GetNameSafe(LookedAtTarget),
                    *Candidate.FeedbackMessage.ToString()
                );
            }
            else
            {
                UE_LOG(
                    LogLibraryInteraction,
                    Log,
                    TEXT("%s: interaction %s is available on %s."),
                    *GetNameSafe(GetOwner()),
                    *UEnum::GetValueAsString(Candidate.InteractionType),
                    *GetNameSafe(LookedAtTarget)
                );
            }
            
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

    UpdateShelfFocus();
    OnInteractionChanged.Broadcast(
        true,
        LookedAtTarget,
        CurrentOption
    );
    UpdateReceiverHoldPreview();
}

void UInteractionComponent::UpdateReceiverHoldPreview()
{
	APickableItemBase* HeldItem = nullptr;
	if (const APawn* Instigator = Cast<APawn>(GetOwner()))
	{
		if (const UCarryComponent* CarryComponent =
			Instigator->FindComponentByClass<UCarryComponent>())
		{
			HeldItem = Cast<APickableItemBase>(CarryComponent->GetHeldItem());
		}
	}

	AInteractableBase* Provider = nullptr;
	if (IsValid(LookedAtTarget)
		&& IsValid(HeldItem)
		&& bHasCurrentOption
		&& CurrentOption.bAvailable
		&& CurrentOption.bUsesHeldItem)
	{
		const FInteractionContext Context = BuildContext(LookedAtTarget);
		if (Context.DistanceToTarget <= InteractionRange)
		{
			if (IsValid(LookedAtTarget->FindReceiverHoldSocketComponent()))
			{
				Provider = LookedAtTarget;
			}
		}
	}

	if (LastPreviewProvider == Provider && LastPreviewItem == HeldItem)
	{
		return;
	}

	LastPreviewProvider = Provider;
	LastPreviewItem = HeldItem;
	ServerSetReceiverHoldPreview(Provider);
}

void UInteractionComponent::ServerSetReceiverHoldPreview_Implementation(
	AInteractableBase* Provider)
{
	const auto ClearServerPreview = [this]()
	{
		if (IsValid(ServerPreviewItem))
		{
			ServerPreviewItem->EndReceiverHoldPreview();
		}
		ServerPreviewItem = nullptr;
	};

	if (!IsValid(Provider))
	{
		ClearServerPreview();
		return;
	}

	const FInteractionContext Context = BuildContext(Provider);
	if (Context.DistanceToTarget > InteractionRange)
	{
		ClearServerPreview();
		return;
	}

	FInteractionOption ServerOption;
	const bool bHasOption =
		IInteractionProvider::Execute_QueryInteraction(
			Provider,
			Context,
			ServerOption);
	if (!bHasOption
		|| !ServerOption.bAvailable
		|| !Context.HeldItem || !Context.HeldItem->IsInteractionAllowedWhileHeld(ServerOption.InteractionType)
		|| !ServerOption.bUsesHeldItem
		|| !IsValid(Context.HeldItem)
		|| !IsValid(Provider->FindReceiverHoldSocketComponent()))
	{
		ClearServerPreview();
		return;
	}

	if (ServerPreviewItem != Context.HeldItem)
	{
		ClearServerPreview();
	}

	if (Provider->SetHeldItemReceiverPreview(Context))
	{
		ServerPreviewItem = Context.HeldItem;
	}
	else
	{
		ClearServerPreview();
	}
}

void UInteractionComponent::RequestCurrentInteraction()
{
    if (!bHasCurrentOption)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("%s requested interaction, but there is no current option."),
            *GetNameSafe(GetOwner()));
        return;
    }
    
    if (!CurrentOption.bAvailable)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("%s requested unavailable interaction on %s. Reason: %s"),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(LookedAtTarget),
            *CurrentOption.FeedbackMessage.ToString());
        return;
    }
    
    if (!IsValid(LookedAtTarget))
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("%s requested interaction, but the target is invalid."),
            *GetNameSafe(GetOwner()));
        return;
    }

    UE_LOG(
        LogLibraryInteraction,
        Log,
        TEXT("%s requesting interaction %s on %s."),
        *GetNameSafe(GetOwner()),
        *UEnum::GetValueAsString(CurrentOption.InteractionType),
        *GetNameSafe(LookedAtTarget)
    );
    
    RequestObjectInteraction(LookedAtTarget, CurrentOption);
}

void UInteractionComponent::RequestObjectInteraction(
    AInteractableBase* Provider,
    const FInteractionOption& Option)
{
    if (!IsValid(Provider))
    {
        UE_LOG(
            LogLibraryInteraction,
            Warning,
            TEXT("%s request rejected: provider is invalid."),
            *GetNameSafe(GetOwner())
        );
        return;
    }

    if (Option.InteractionType == ELibraryInteractionType::None)
    {
        UE_LOG(
            LogLibraryInteraction,
            Warning,
            TEXT("%s request rejected: interaction type is None for %s."),
            *GetNameSafe(GetOwner()),
            *GetNameSafe(Provider)
        );
        return;
    }

    UE_LOG(
        LogLibraryInteraction,
        Log,
        TEXT("%s sending interaction %s to server for %s."),
        *GetNameSafe(GetOwner()),
        *UEnum::GetValueAsString(Option.InteractionType),
        *GetNameSafe(Provider)
    );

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
    if (BookPhase != EBookInteractionPhase::Idle)
    {
        UE_LOG(LogLibraryInteraction, Warning, TEXT("%s interaction blocked during a book action."),
            *GetNameSafe(GetOwner()));
        ShowInteractionError(this, NSLOCTEXT("BookInteraction", "Busy", "Finish the book interaction first."));
        return;
    }
    if (!IsValid(Provider))
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected interaction: provider is invalid."));
        return;
    }

    if (RequestedAction == ELibraryInteractionType::None)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected interaction on %s: requested type is None."),
            *GetNameSafe(Provider));
        return;
    }

    if (!Provider->GetClass()->ImplementsInterface(
            UInteractionProvider::StaticClass()))
    {
        UE_LOG(LogLibraryInteraction, Error,
            TEXT("Server rejected interaction: %s does not implement UInteractionProvider."),
            *GetNameSafe(Provider));
        return;
    }

    const FInteractionContext Context = BuildContext(Provider);

    if (Context.HeldItem && !Context.HeldItem->IsInteractionAllowedWhileHeld(RequestedAction))
    {
        UE_LOG(LogLibraryInteraction, Warning, TEXT("Server rejected action restricted by held item."));
        return;
    }

    if (Context.DistanceToTarget > InteractionRange)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected interaction on %s: target is out of range (%.1f > %.1f)."),
            *GetNameSafe(Provider), Context.DistanceToTarget, InteractionRange);
        return;
    }

    FInteractionOption ServerOption;
    const bool bHasOption =
        IInteractionProvider::Execute_QueryInteraction(
            Provider,
            Context,
            ServerOption
        );
    
    if (!bHasOption)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected %s on %s: provider returned no option."),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider));
        return;
    }
    
    if (!ServerOption.bAvailable)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected %s on %s: unavailable. Reason: %s"),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider),
            *ServerOption.FeedbackMessage.ToString());
        if (!ServerOption.FeedbackMessage.IsEmpty())
            ShowInteractionError(this, ServerOption.FeedbackMessage);
        return;
    }
    
    if (ServerOption.InteractionType != RequestedAction)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected request for %s on %s: provider offers %s."),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider),
            *UEnum::GetValueAsString(ServerOption.InteractionType));
        return;
    }
    
    if (ServerOption.Subject != RequestedSubject)
    {
        UE_LOG(LogLibraryInteraction, Warning,
            TEXT("Server rejected %s on %s: requested subject %s does not match current subject %s."),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider),
            *GetNameSafe(RequestedSubject),
            *GetNameSafe(ServerOption.Subject));
        return;
    }

    if ((RequestedAction == ELibraryInteractionType::PickUp && Cast<ABookBase>(Provider)) ||
        (RequestedAction == ELibraryInteractionType::Place && Cast<ABookshelfBase>(Provider) &&
            Cast<ABookBase>(Context.HeldItem)))
    {
        if (!BeginBookAction(Provider, Context, RequestedAction))
            ShowInteractionError(this, NSLOCTEXT("BookInteraction", "Reserved",
                "The book or shelf space is no longer available."));
        ClientRefreshInteraction();
        return;
    }

    const bool bHandled =
        IInteractionProvider::Execute_HandleInteraction(
            Provider,
            Context,
            ServerOption
        );

    if (bHandled)
    {
        if (ServerOption.bUsesHeldItem && IsValid(Context.HeldItem))
        {
            Context.HeldItem->CompleteSuccessfulUse();
        }
        ClientRefreshInteraction();
        UE_LOG(
            LogLibraryInteraction,
            Log,
            TEXT("Server handled %s on %s successfully."),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider)
        );
    }
    else
    {
        UE_LOG(
            LogLibraryInteraction,
            Warning,
            TEXT("Server handler failed for %s on %s."),
            *UEnum::GetValueAsString(RequestedAction),
            *GetNameSafe(Provider)
        );
    }
}

void UInteractionComponent::ClientRefreshInteraction_Implementation()
{
	LastPreviewProvider = nullptr;
	LastPreviewItem = nullptr;
	RefreshInteraction();
}
