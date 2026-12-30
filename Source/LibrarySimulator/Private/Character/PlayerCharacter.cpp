// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Character/PlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Character/CharacterMovementDataAsset.h"
#include "Input/PlayerInputDataAsset.h"
#include "InputMappingContext.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Interaction/InteractableBase.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/LibInventoryComponent.h"
#include "Inventory/UI/LibInventoryScreenWidget.h"
#include "Logging/LibraryLogCategories.h"
#include "UObject/ConstructorHelpers.h"

APlayerCharacter::APlayerCharacter()
{
    static ConstructorHelpers::FObjectFinder<UAnimMontage> ReachMontage(
        TEXT("/Game/Characters/Mannequins/Anims/Interactions/AM_Reach_Book.AM_Reach_Book"));
    BookReachMontage = ReachMontage.Object;
    PrimaryActorTick.bCanEverTick = true;

    InteractionComponent =
        CreateDefaultSubobject<UInteractionComponent>(
            TEXT("InteractionComponent")
        );

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(
        TEXT("FirstPersonCamera")
    );
    
    CarryComponent = CreateDefaultSubobject<UCarryComponent>(TEXT("CarryComponent"));
    InventoryComponent =CreateDefaultSubobject<ULibInventoryComponent>(TEXT("InventoryComponent"));

    FirstPersonCamera->SetupAttachment(GetRootComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->bUsePawnControlRotation = true;
    FirstPersonCamera->bEnableFirstPersonFieldOfView = true;
    FirstPersonCamera->bEnableFirstPersonScale = true;
    FirstPersonCamera->FirstPersonFieldOfView = 70.0f;
    FirstPersonCamera->FirstPersonScale = 0.6f;

    GetMesh()->SetOwnerNoSee(true);
    // The local first-person mesh copies the body pose even when the body is hidden from its owner.
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMesh"));
    FirstPersonMesh->SetupAttachment(GetMesh());
    FirstPersonMesh->AddTickPrerequisiteComponent(GetMesh());
    FirstPersonMesh->SetOnlyOwnerSee(true);
    FirstPersonMesh->SetVisibility(false);
    FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
    FirstPersonMesh->SetCollisionProfileName(TEXT("NoCollision"));
    
    HoldPoint = CreateDefaultSubobject<USceneComponent>(TEXT("HoldPoint"));
    HoldPoint->SetupAttachment(FirstPersonCamera);
    HoldPoint->SetRelativeLocation(FVector(60.0f, 15.0f, -20.0f));

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;
}

void APlayerCharacter::PlayBookReachAnimation()
{
    UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
    if (BookReachMontage && AnimInstance)
        AnimInstance->Montage_Play(BookReachMontage);
}

void APlayerCharacter::BeginPlay()
{
    ABaseCharacter::BeginPlay();

    if (!HasAuthority())
    {
        return;
    }

    if (!IsValid(InventoryComponent))
    {
        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("%s cannot initialize inventory: InventoryComponent is invalid."),
            *GetNameSafe(this)
        );
        return;
    }

    FText FailureReason;
    if (!InventoryComponent->InitializeInventory(FailureReason))
    {
        UE_LOG(
            LogLibraryInventory,
            Error,
            TEXT("%s failed to initialize its starting inventory. Reason: %s"),
            *GetNameSafe(this),
            *FailureReason.ToString()
        );
    }
}

void APlayerCharacter::Tick(float DeltaSeconds)
{
    ABaseCharacter::Tick(DeltaSeconds);
    // Unpossessing (for example with PIE eject) must also hide the FP copy.
    const bool bLocalPlayerView = IsPlayerControlled() && IsLocallyControlled();
    if (FirstPersonMesh->IsVisible() != bLocalPlayerView)
    {
        FirstPersonMesh->SetVisibility(bLocalPlayerView);
    }
    if (GetMesh()->bOwnerNoSee != bLocalPlayerView)
    {
        GetMesh()->SetOwnerNoSee(bLocalPlayerView);
    }
    UpdateInteractionTrace();
}

void APlayerCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();

    if (!IsLocallyControlled() || !InputData)
    {
        return;
    }

    UInputMappingContext* GameplayContext =
        InputData->GetMappingContext(EInputMappingContextType::Gameplay);

    if (GameplayContext)
    {
        AddInputMappingContext(GameplayContext, 0);
    }
}

void APlayerCharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->bOrientRotationToMovement = false;
}

void APlayerCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (!InputData)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("PlayerCharacter: InputData is not assigned.")
        );

        return;
    }

    UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!EnhancedInputComponent)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("PlayerCharacter: PlayerInputComponent is not EnhancedInputComponent.")
        );

        return;
    }

    for (const FPlayerInputBinding& Binding : InputData->InputBindings)
    {
        if (!Binding.InputAction)
        {
            continue;
        }

        EnhancedInputComponent->BindAction(
            Binding.InputAction,
            Binding.TriggerEvent,
            this,
            &APlayerCharacter::HandleInputAction,
            Binding.Action,
            Binding.TriggerEvent
        );
    }
}

void APlayerCharacter::AddInputMappingContext(
    UInputMappingContext* MappingContext,
    int32 Priority)
{
    if (!MappingContext)
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(GetController());

    if (!PlayerController)
    {
        return;
    }

    ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();

    if (!LocalPlayer)
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
        LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

    if (!InputSubsystem)
    {
        return;
    }

    InputSubsystem->AddMappingContext(MappingContext, Priority);
}

UCarryComponent* APlayerCharacter::GetCarryComponent() const
{
    return CarryComponent;
}

UInteractionComponent* APlayerCharacter::GetInteractionComponent() const
{
    return InteractionComponent;
}

ULibInventoryComponent* APlayerCharacter::GetInventoryComponent() const
{
    return InventoryComponent;
}

void APlayerCharacter::CloseInventoryUIAfterHold()
{
	if (IsLocallyControlled() && bIsInventoryOpen)
	{
		CloseInventoryUI();
	}
}

USceneComponent* APlayerCharacter::GetHoldPoint() const
{
    return HoldPoint;
}

void APlayerCharacter::HandleInputAction(
    const FInputActionValue& Value,
    EPlayerInputAction Action,
    ETriggerEvent TriggerEvent)
{
    if (bIsInventoryOpen && Action != EPlayerInputAction::OpenInventory)
    {
        return;
    }

    switch (Action)
    {
    case EPlayerInputAction::Move:
        if (TriggerEvent == ETriggerEvent::Triggered)
        {
            FVector2D MovementVector = Value.Get<FVector2D>();

            if (MovementVector.SizeSquared() > 1.0f)
            {
                MovementVector.Normalize();
            }

            const FRotator YawRotation(
                0.0f,
                GetControlRotation().Yaw,
                0.0f
            );

            const FVector ForwardDirection = YawRotation.Vector();

            const FVector RightDirection =
                FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

            AddMovementInput(ForwardDirection, MovementVector.Y);
            AddMovementInput(RightDirection, MovementVector.X);
        }
        break;

    case EPlayerInputAction::Look:
        if (TriggerEvent == ETriggerEvent::Triggered)
        {
            const FVector2D LookVector = Value.Get<FVector2D>();

            AddControllerYawInput(LookVector.X);
            AddControllerPitchInput(LookVector.Y);
        }
        break;

    case EPlayerInputAction::Sprint:
        if (TriggerEvent == ETriggerEvent::Started)
        {
            SetSprinting(true);
        }
        else if (
            TriggerEvent == ETriggerEvent::Completed
            || TriggerEvent == ETriggerEvent::Canceled)
        {
            SetSprinting(false);
        }
        break;

    case EPlayerInputAction::Jump:
        if (TriggerEvent == ETriggerEvent::Started)
        {
            Jump();
        }
        else if (TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled)
        {
            StopJumping();
        }
        break;

    case EPlayerInputAction::Interact:
        if (TriggerEvent == ETriggerEvent::Started
            && InteractionComponent
            && InteractionComponent->HasCurrentOption())
        {
            InteractionComponent->RequestCurrentInteraction();
        }
        break;
    
    case EPlayerInputAction::Drop:
        if (TriggerEvent == ETriggerEvent::Started
            && CarryComponent
            && InteractionComponent)
        {
            AActor* HeldItem = CarryComponent->GetHeldItem();
            if (AInteractableBase* Provider = Cast<AInteractableBase>(HeldItem))
            {
                FInteractionOption DropOption;
                DropOption.InteractionType = ELibraryInteractionType::Drop;
                DropOption.Subject = HeldItem;
                DropOption.bAvailable = true;

                InteractionComponent->RequestObjectInteraction(
                    Provider,
                    DropOption
                );
            }
        }
        break;

    case EPlayerInputAction::OpenInventory:
        if (TriggerEvent == ETriggerEvent::Started)
        {
            ToggleInventoryUI();
        }
        break;

    case EPlayerInputAction::None:
    default:
        break;
    }

    OnPlayerInputAction.Broadcast(Action, TriggerEvent, Value);
}

void APlayerCharacter::ToggleInventoryUI()
{
	if (bIsInventoryOpen)
	{
		CloseInventoryUI();
	}
	else
	{
		OpenInventoryUI();
	}
}

void APlayerCharacter::OpenInventoryUI()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	APlayerController* PlayerController =
		Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot open inventory UI: PlayerController is invalid."),
			*GetNameSafe(this));
		return;
	}

	if (!InventoryScreenWidgetClass)
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot open inventory UI: InventoryScreenWidgetClass is not assigned."),
			*GetNameSafe(this));
		return;
	}

	if (!IsValid(InventoryScreenWidget))
	{
		InventoryScreenWidget = CreateWidget<ULibInventoryScreenWidget>(
			PlayerController,
			InventoryScreenWidgetClass
		);
	}

	if (!IsValid(InventoryScreenWidget)
		|| !InventoryScreenWidget->InitializeFromInventory(InventoryComponent))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot open inventory UI: widget creation or inventory initialization failed."),
			*GetNameSafe(this));
		return;
	}

	InventoryScreenWidget->AddToViewport(100);
	SetSprinting(false);
	StopJumping();
	bIsInventoryOpen = true;

	PlayerController->SetShowMouseCursor(true);
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(InventoryScreenWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
}

void APlayerCharacter::CloseInventoryUI()
{
	APlayerController* PlayerController =
		Cast<APlayerController>(GetController());

	if (IsValid(InventoryScreenWidget))
	{
		InventoryScreenWidget->RemoveFromParent();
	}

	bIsInventoryOpen = false;

	if (PlayerController)
	{
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}

void APlayerCharacter::UpdateInteractionTrace()
{
    if (!IsLocallyControlled()
        || !FirstPersonCamera
        || !InteractionComponent)
    {
        return;
    }

    const FVector Start = FirstPersonCamera->GetComponentLocation();
    const FVector End =
        Start + FirstPersonCamera->GetForwardVector() * FocusTraceDistance;

    FHitResult Hit;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    if (CarryComponent && IsValid(CarryComponent->GetHeldItem()))
    {
        QueryParams.AddIgnoredActor(CarryComponent->GetHeldItem());
    }

    // Held items must not obstruct interaction with the shelf or door behind
    // them, including items held by other players.
    while (GetWorld()->LineTraceSingleByChannel(
        Hit, Start, End, ECC_GameTraceChannel1, QueryParams))
    {
        APickableItemBase* Pickup = Cast<APickableItemBase>(Hit.GetActor());
        const APawn* Holder = Pickup ? Cast<APawn>(Pickup->GetOwner()) : nullptr;
        const UCarryComponent* HolderCarry = Holder
            ? Holder->FindComponentByClass<UCarryComponent>() : nullptr;
        if (!HolderCarry || HolderCarry->GetHeldItem() != Pickup)
            break;
        QueryParams.AddIgnoredActor(Pickup);
        Hit = FHitResult();
    }

    AInteractableBase* Target = Cast<AInteractableBase>(Hit.GetActor());

    // When nothing interactable is under the crosshair, use the held item as
    // the provider so its own interaction option (Drop) remains available.
    if (!IsValid(Target) && CarryComponent)
    {
        Target = Cast<AInteractableBase>(CarryComponent->GetHeldItem());
    }

    InteractionComponent->SetLookedAtTarget(Target);
}

void APlayerCharacter::SetSprinting(bool bNewSprinting)
{
    if (bIsSprinting == bNewSprinting)
    {
        return;
    }

    bIsSprinting = bNewSprinting;
    ApplySprintMovementSpeed();
}

void APlayerCharacter::ApplySprintMovementSpeed() const
{
    const UCharacterMovementDataAsset* MovementDataAsset = GetMovementData();

    if (!MovementDataAsset)
    {
        return;
    }

    GetCharacterMovement()->MaxWalkSpeed = bIsSprinting
        ? MovementDataAsset->SprintSpeed
        : MovementDataAsset->WalkSpeed;
}
