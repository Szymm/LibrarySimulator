
// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Character/PlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Character/CharacterMovementDataAsset.h"
#include "Input/PlayerInputDataAsset.h"
#include "InputMappingContext.h"

APlayerCharacter::APlayerCharacter()
{
    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(
        TEXT("FirstPersonCamera")
    );

    FirstPersonCamera->SetupAttachment(GetRootComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->bUsePawnControlRotation = true;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;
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

    GetCharacterMovement()->bOrientRotationToMovement = false;
}

void APlayerCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent
)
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
    int32 Priority
)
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

void APlayerCharacter::HandleInputAction(
    const FInputActionValue& Value,
    EPlayerInputAction Action,
    ETriggerEvent TriggerEvent
)
{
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
            TriggerEvent == ETriggerEvent::Completed ||
            TriggerEvent == ETriggerEvent::Canceled
        )
        {
            SetSprinting(false);
        }
        break;

    default:
        break;
    }

    OnPlayerInputAction.Broadcast(Action, TriggerEvent, Value);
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
