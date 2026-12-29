// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/PickableItemBase.h"

#include "Character/PlayerCharacter.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/OverlapResult.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Logging/LibraryLogCategories.h"
#include "Net/UnrealNetwork.h"

APickableItemBase::APickableItemBase()
{
	PrimaryActorTick.bCanEverTick = true;
	SetReplicates(true);
	SetReplicateMovement(true);
	bCanReceiveHeldItems = false;
}

bool APickableItemBase::IsInteractionAllowedWhileHeld(ELibraryInteractionType Action) const
{
	return Action != ELibraryInteractionType::None
		&& (!bRestrictActionsWhileHeld || AllowedActionsWhileHeld.Contains(Action));
}

void APickableItemBase::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APickableItemBase, InventoryItemDefinition);
	DOREPLIFETIME(APickableItemBase, ItemVariantId);
}

void APickableItemBase::OnRep_ItemIdentity()
{
	const APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (!OwningPawn || !OwningPawn->IsLocallyControlled()) return;

	if (UInteractionComponent* Interaction =
		OwningPawn->FindComponentByClass<UInteractionComponent>())
	{
		Interaction->RefreshInteraction();
	}
}

void APickableItemBase::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(ObjectMesh))
	{
		// Blueprint collision presets may override the native defaults.
		ObjectMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		DefaultObjectMeshRelativeTransform = ObjectMesh->GetRelativeTransform();
	}
}

FTransform APickableItemBase::GetDesiredCarryTransform() const
{
	if (!IsValid(CarryTarget))
	{
		return FTransform::Identity;
	}

	const FTransform CarryTargetTransform =
		CarryTarget->GetComponentTransform();
	const FVector DesiredLocation =
		CarryTargetTransform.TransformPosition(CarryLocationOffset);
	const FQuat DesiredRotation =
		CarryTargetTransform.GetRotation()
		* CarryRotationOffset.Quaternion();

	return FTransform(
		DesiredRotation,
		DesiredLocation,
		ObjectMesh->GetComponentScale()
	);
}

FTransform APickableItemBase::GetDesiredReceiverPreviewTransform() const
{
	if (!IsValid(ReceiverPreviewMesh)
		|| ReceiverPreviewSocketName.IsNone()
		|| !ReceiverPreviewMesh->DoesSocketExist(ReceiverPreviewSocketName))
	{
		return GetDesiredCarryTransform();
	}

	FTransform Preview = ReceiverPreviewMesh->GetSocketTransform(
		ReceiverPreviewSocketName,
		RTS_World);
	Preview.SetScale3D(ObjectMesh->GetComponentScale());
	return Preview;
}

void APickableItemBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	if (IsValid(CarryTarget))
	{
		if (bReceiverHoldPreviewActive)
		{
			if (IsValid(ReceiverPreviewMesh)
				&& ReceiverPreviewMesh->DoesSocketExist(ReceiverPreviewSocketName))
			{
				UpdateCarryTransform(GetDesiredReceiverPreviewTransform());
				return;
			}

			EndReceiverHoldPreview();
		}

		const FTransform DesiredCarryTransform = GetDesiredCarryTransform();
		// First try to return to the hand. A blocked item may have become free
		// since the previous frame, even if the player has already moved away.
		UpdateCarryTransform(DesiredCarryTransform);
		const float DistanceToHoldPoint = FVector::Distance(
			ObjectMesh->GetComponentLocation(), DesiredCarryTransform.GetLocation());

		if (DistanceToHoldPoint > MaxCarryDistance)
		{
			UE_LOG(
				LogLibraryInteraction,
				Warning,
				TEXT("%s exceeded carry range: %.1f > %.1f. Dropping."),
				*GetNameSafe(this),
				DistanceToHoldPoint,
				MaxCarryDistance
			);
			
			DropFromHands();
			return;
		}

		return;
	}

	if (!bDroppedPhysicsActive)
	{
		return;
	}

	UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh);

	if (!ObjectPrimitive || !ObjectPrimitive->IsSimulatingPhysics())
	{
		UE_LOG(
			LogLibraryInteraction,
			Warning,
			TEXT("%s stopped settling because ObjectMesh is invalid or physics is no longer active."),
			*GetNameSafe(this)
		);
		bDroppedPhysicsActive = false;
		return;
	}

	const bool bAlmostStopped =
		ObjectPrimitive->GetPhysicsLinearVelocity().Size()
			<= SettleLinearSpeed
		&& ObjectPrimitive->GetPhysicsAngularVelocityInDegrees().Size()
			<= SettleAngularSpeed;

	if (!bAlmostStopped)
	{
		TimeBelowSettleSpeed = 0.0f;
		return;
	}

	TimeBelowSettleSpeed += DeltaSeconds;

	if (TimeBelowSettleSpeed >= SettleDuration)
	{
		const FTransform SettledMeshTransform = ObjectPrimitive->GetComponentTransform();
		ObjectPrimitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
		ObjectPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		ObjectPrimitive->SetSimulatePhysics(false);

		const FTransform ActorTransform =
			DefaultObjectMeshRelativeTransform.Inverse()
			* SettledMeshTransform;
		SetActorTransform(
			ActorTransform,
			false,
			nullptr,
			ETeleportType::TeleportPhysics
		);
		ObjectMesh->AttachToComponent(
			SceneRoot,
			FAttachmentTransformRules::KeepRelativeTransform
		);
		ObjectMesh->SetRelativeTransform(DefaultObjectMeshRelativeTransform);

		bDroppedPhysicsActive = false;
		
		UE_LOG(
			LogLibraryInteraction,
			Log,
			TEXT("%s settled after drop; physics disabled."),
			*GetNameSafe(this)
		);
	}
}

bool APickableItemBase::QueryInteraction_Implementation(const FInteractionContext& Context,
                                                        FInteractionOption& OutOption)
{
	OutOption = FInteractionOption();

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(Context.Instigator);

	if (!IsValid(Character))
	{
		UE_LOG(
			LogLibraryInteraction,
			Warning,
			TEXT("%s cannot provide an interaction: instigator is not a valid player character."),
			*GetNameSafe(this)
		);
		return false;
	}
	
	if (!Character->GetCarryComponent())
	{
		UE_LOG(
			LogLibraryInteraction,
			Error,
			TEXT("%s cannot provide an interaction: %s has no CarryComponent."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
		return false;
	}

	UCarryComponent* Carry = Character->GetCarryComponent();

	OutOption.ObjectPrompt = GetObjectPrompt();

	if (Carry->GetHeldItem() == this)
	{
		UE_LOG(
			LogLibraryInteraction,
			Log,
			TEXT("%s is held by %s and offers drop."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
		
		OutOption.InteractionType = ELibraryInteractionType::Drop;
		OutOption.Subject = this;
		OutOption.bAvailable = true;
		return true;
	}

	OutOption.InteractionType = ELibraryInteractionType::PickUp;
	OutOption.Subject = this;
	OutOption.bAvailable = CanBePickedUp(Character);
	
	if (OutOption.bAvailable)
	{
		UE_LOG(
			LogLibraryInteraction,
			Log,
			TEXT("%s offers pickup to %s."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
	}
	else
	{
		UE_LOG(
			LogLibraryInteraction,
			Warning,
			TEXT("%s cannot currently be picked up by %s: hands occupied or CanBePickedUp returned false."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
	}

	return true;
}

bool APickableItemBase::HandleInteraction_Implementation(const FInteractionContext& Context,
	const FInteractionOption& Option)
{
	APlayerCharacter* Character =
		Cast<APlayerCharacter>(Context.Instigator);

	if (!IsValid(Character))
	{
		UE_LOG(
			LogLibraryInteraction,
			Warning,
			TEXT("%s interaction failed: instigator is not a valid player character."),
			*GetNameSafe(this)
		);
		return false;
	}
	if (Option.InteractionType == ELibraryInteractionType::PickUp)
	{
		if (!CanBePickedUp(Character))
		{
			return false;
		}

		if (ShouldAutoStoreOnPickup())
		{
			ULibInventoryComponent* Inventory = Character->GetInventoryComponent();
			int32 StoredCell = INDEX_NONE;
			EInventorySlot StoredSlot = EInventorySlot::None;
			FText StoreFailure;
			if (IsValid(Inventory)
				&& Inventory->TryAddItemToAnyAllowedSlot(
					InventoryItemDefinition,
					ItemVariantId,
					StoredCell,
					StoredSlot,
					StoreFailure))
			{
				UE_LOG(LogLibraryInventory, Log,
					TEXT("%s auto-stored pickup %s in %s cell %d."),
					*GetNameSafe(Character), *GetNameSafe(this),
					*UEnum::GetValueAsString(StoredSlot), StoredCell);
				return Destroy();
			}
			UE_LOG(LogLibraryInventory, Log,
				TEXT("%s could not auto-store %s; it will be picked up. Reason: %s"),
				*GetNameSafe(Character), *GetNameSafe(this),
				*StoreFailure.ToString());
		}

		if (AActor* HeldActor = Character->GetCarryComponent()->GetHeldItem())
		{
			APickableItemBase* HeldPickup = Cast<APickableItemBase>(HeldActor);
			if (!IsValid(HeldPickup) || !HeldPickup->DropFromHands())
			{
				return false;
			}
		}
		return BeginCarry(Character->GetHoldPoint());
	}

	if (Option.InteractionType == ELibraryInteractionType::Drop)
	{
		return DropFromHands();
	}

	UE_LOG(
		LogLibraryInteraction,
		Warning,
		TEXT("%s cannot handle interaction type %s."),
		*GetNameSafe(this),
		*UEnum::GetValueAsString(Option.InteractionType)
	);
	return false;
}

bool APickableItemBase::CanBePickedUp_Implementation(APlayerCharacter* Character) const
{
	const bool bCanPickUp = IsValid(Character) && CanInteract(Character);

	if (!bCanPickUp)
	{
		UE_LOG(
			LogLibraryInteraction,
			Warning,
			TEXT("%s rejected pickup for %s: character is invalid or CanInteract returned false."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
	}

	return bCanPickUp;
}

bool APickableItemBase::BeginCarry(USceneComponent* HoldPoint)
{
	if (!HasAuthority())
	{
		UE_LOG(LogLibraryInteraction, Warning,
			TEXT("%s cannot begin carry: call was not made on authority."),
			*GetNameSafe(this));
		return false;
	}

	if (!IsValid(HoldPoint))
	{
		UE_LOG(LogLibraryInteraction, Warning,
			TEXT("%s cannot begin carry: hold point is invalid."),
			*GetNameSafe(this));
		return false;
	}

	UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh);

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(HoldPoint->GetOwner());

	if (!ObjectPrimitive
		|| !Character
		|| !Character->GetCarryComponent()
		|| !Character->GetCarryComponent()->TrySetHeldItem(this))
	{
		UE_LOG(
			LogLibraryInteraction,
			Log,
			TEXT("%s failed to be held by %s."),
			*GetNameSafe(this),
			*GetNameSafe(Character)
		);
		return false;
	}

	CarryTarget = HoldPoint;
	bDroppedPhysicsActive = false;
	TimeBelowSettleSpeed = 0.0f;
	// Physics detaches a non-root mesh. The scene root may still be at the
	// original spawn location, so recover it from the actual mesh position
	// before starting the carry sweep.
	const FTransform PickupMeshWorld = ObjectMesh->GetComponentTransform();
	// A shelf attaches books to its root. Detach before moving the pickup,
	// otherwise movement replication can keep sending an attachment instead
	// of the world transform used by the carry sweep.
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetOwner(Character);

	ObjectPrimitive->SetSimulatePhysics(false);
	ObjectPrimitive->SetEnableGravity(false);
	ObjectPrimitive->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	if (ObjectMesh->GetAttachParent() != SceneRoot)
	{
		const FTransform PickupRootWorld =
			DefaultObjectMeshRelativeTransform.Inverse() * PickupMeshWorld;
		SetActorTransform(PickupRootWorld, false, nullptr, ETeleportType::TeleportPhysics);
		ObjectMesh->AttachToComponent(
			SceneRoot,
			FAttachmentTransformRules::KeepWorldTransform
		);
		ObjectMesh->SetRelativeTransform(DefaultObjectMeshRelativeTransform);
	}

	UpdateCarryTransform(GetDesiredCarryTransform());
	ForceNetUpdate();
	
	UE_LOG(
		LogLibraryInteraction,
		Log,
		TEXT("%s is now held by %s."),
		*GetNameSafe(this),
		*GetNameSafe(Character)
	);

	return true;
}

bool APickableItemBase::InitializeFromInventoryItem(
	const ULibInventoryItemInstance* ItemInstance)
{
	if (!HasAuthority() || !IsValid(ItemInstance))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot initialize from inventory: authority or item instance is invalid."),
			*GetNameSafe(this));
		return false;
	}

	ULibInventoryItemDefinition* Definition = ItemInstance->GetDefinition();
	if (!IsValid(Definition))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot initialize from inventory item %s: item definition is invalid."),
			*GetNameSafe(this),
			*GetNameSafe(ItemInstance));
		return false;
	}

	InventoryItemDefinition = Definition;
	ItemVariantId = ItemInstance->GetVariantId();
	ForceNetUpdate();

	UE_LOG(LogLibraryInventory, Log,
		TEXT("%s initialized from inventory item %s with variant '%s'."),
		*GetNameSafe(this),
		*GetNameSafe(Definition),
		*ItemVariantId.ToString());
	return true;
}

bool APickableItemBase::ConsumeIntoInventory()
{
	if (!HasAuthority() || !IsValid(CarryTarget))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot be stored: it is not held by an authoritative player."),
			*GetNameSafe(this));
		return false;
	}

	APlayerCharacter* Character = Cast<APlayerCharacter>(CarryTarget->GetOwner());
	UCarryComponent* CarryComponent =
		IsValid(Character) ? Character->GetCarryComponent() : nullptr;
	if (!IsValid(CarryComponent) || CarryComponent->GetHeldItem() != this)
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s cannot be stored: its owning player's carry state does not match."),
			*GetNameSafe(this));
		return false;
	}

	// The temporary receiver preview attaches this actor to the target mesh.
	// Detach before clearing CarryTarget or destroying/storing the item.
	EndReceiverHoldPreview();
	CarryComponent->ClearHeldItem(this);
	CarryTarget = nullptr;
	SetOwner(nullptr);

	if (UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh))
	{
		ObjectPrimitive->SetSimulatePhysics(false);
		ObjectPrimitive->SetEnableGravity(false);
		ObjectPrimitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	UE_LOG(LogLibraryInventory, Log,
		TEXT("%s was consumed into the inventory."),
		*GetNameSafe(this));
	return Destroy();
}

bool APickableItemBase::CompleteSuccessfulUse()
{
	EndReceiverHoldPreview();

	if (!bReturnToInventoryAfterUse)
	{
		UE_LOG(LogLibraryInteraction, Log,
			TEXT("%s was used successfully and remains held (return-to-inventory disabled)."),
			*GetNameSafe(this));
		return true;
	}

	APlayerCharacter* Character = IsValid(CarryTarget)
		? Cast<APlayerCharacter>(CarryTarget->GetOwner())
		: nullptr;
	ULibInventoryComponent* Inventory = IsValid(Character)
		? Character->GetInventoryComponent()
		: nullptr;
	int32 CellIndex = INDEX_NONE;
	EInventorySlot Slot = EInventorySlot::None;
	FText FailureReason;
	if (!IsValid(Inventory)
		|| !Inventory->TryAddItemToAnyAllowedSlot(
			InventoryItemDefinition, ItemVariantId, CellIndex, Slot, FailureReason))
	{
		UE_LOG(LogLibraryInventory, Warning,
			TEXT("%s was used successfully but could not return to inventory; it stays held. Reason: %s"),
			*GetNameSafe(this), *FailureReason.ToString());
		return false;
	}

	return ConsumeIntoInventory();
}

void APickableItemBase::UpdateCarryTransform(const FTransform& DesiredTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!IsValid(ObjectMesh)
		|| !IsValid(SceneRoot)
		|| ObjectMesh->GetAttachParent() != SceneRoot)
	{
		UE_LOG(
			LogLibraryInteraction,
			Error,
			TEXT("%s cannot update carry transform: ObjectMesh is invalid or not attached to SceneRoot."),
			*GetNameSafe(this)
		);
		return;
	}

	// Carrying is a teleport. Only the destination must be clear.
	FComponentQueryParams Params(SCENE_QUERY_STAT(CarryDestination), nullptr);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(GetOwner());
	Params.bIgnoreTouches = true;
	TArray<FOverlapResult> Overlaps;
	const bool bBlocked = !bReceiverHoldPreviewActive &&
		GetWorld()->ComponentOverlapMulti(Overlaps, ObjectMesh,
			DesiredTransform.GetLocation(), DesiredTransform.GetRotation(), Params);
	if (bBlocked)
	{
		const FOverlapResult* Blocker = Overlaps.FindByPredicate(
			[](const FOverlapResult& Result) { return Result.bBlockingHit; });
		UPrimitiveComponent* Component = Blocker ? Blocker->GetComponent() : nullptr;
		if (!bCarryDestinationBlocked || LastCarryBlocker.Get() != Component)
		{
			UE_LOG(LogLibraryInteraction, Warning,
				TEXT("%s carry destination blocked by %s / %s at %s. Current: %s."),
				*GetNameSafe(this), *GetNameSafe(Blocker ? Blocker->GetActor() : nullptr),
				*GetNameSafe(Component), *DesiredTransform.GetLocation().ToString(),
				*ObjectMesh->GetComponentLocation().ToString());
		}
		bCarryDestinationBlocked = true;
		LastCarryBlocker = Component;
		return;
	}
	if (bCarryDestinationBlocked)
	{
		UE_LOG(LogLibraryInteraction, Log, TEXT("%s carry destination is clear; teleporting."), *GetNameSafe(this));
	}
	bCarryDestinationBlocked = false;
	LastCarryBlocker.Reset();
	const FTransform ActorTransform = ObjectMesh->GetRelativeTransform().Inverse() * DesiredTransform;
	SetActorTransform(ActorTransform, false, nullptr, ETeleportType::TeleportPhysics);
}

bool APickableItemBase::BeginReceiverHoldPreview(
	UStaticMeshComponent* ReceiverMesh,
	FName SocketName)
{
	if (!HasAuthority()
		|| !IsValid(ReceiverMesh)
		|| SocketName.IsNone()
		|| !ReceiverMesh->DoesSocketExist(SocketName)
		|| !IsValid(CarryTarget))
	{
		return false;
	}

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(CarryTarget->GetOwner());
	UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh);
	if (!IsValid(Character)
		|| !IsValid(ObjectPrimitive)
		|| !IsValid(Character->GetCarryComponent())
		|| Character->GetCarryComponent()->GetHeldItem() != this)
	{
		return false;
	}

	if (!AttachToComponent(
			ReceiverMesh,
			FAttachmentTransformRules::KeepWorldTransform,
			SocketName))
	{
		return false;
	}
	ObjectPrimitive->SetSimulatePhysics(false);
	ObjectPrimitive->SetEnableGravity(false);
	ObjectPrimitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ReceiverPreviewMesh = ReceiverMesh;
	ReceiverPreviewSocketName = SocketName;
	bReceiverHoldPreviewActive = true;
	UpdateCarryTransform(GetDesiredReceiverPreviewTransform());

	UE_LOG(LogLibraryInteraction, Log,
		TEXT("%s is previewing at receiver socket %s on %s and remains held."),
		*GetNameSafe(this),
		*GetNameSafe(ReceiverMesh),
		*SocketName.ToString());
	return true;
}

void APickableItemBase::EndReceiverHoldPreview()
{
	if (!bReceiverHoldPreviewActive)
	{
		return;
	}

	bReceiverHoldPreviewActive = false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	ReceiverPreviewMesh = nullptr;
	ReceiverPreviewSocketName = NAME_None;

	if (IsValid(ObjectMesh) && IsValid(CarryTarget))
	{
		ObjectMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		UpdateCarryTransform(GetDesiredCarryTransform());
	}

	UE_LOG(LogLibraryInteraction, Log,
		TEXT("%s left receiver hold-point preview and returned to its carry target."),
		*GetNameSafe(this));
}

bool APickableItemBase::DropFromHands()
{
	if (!HasAuthority() || !IsValid(CarryTarget))
	{
		return false;
	}

	UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh);

	APlayerCharacter* Character =
		Cast<APlayerCharacter>(CarryTarget->GetOwner());

	if (!ObjectPrimitive || !Character || !Character->GetCarryComponent())
	{
		return false;
	}

	// Return from a receiver socket to the held transform before dropping.
	EndReceiverHoldPreview();
	const FVector DropVelocity = Character->GetVelocity();

	Character->GetCarryComponent()->ClearHeldItem(this);

	CarryTarget = nullptr;
	SetOwner(nullptr);
	return DropToWorld(DropVelocity);
}

bool APickableItemBase::DropToWorld(const FVector& InitialVelocity)
{
	if (!HasAuthority() || IsValid(CarryTarget))
	{
		UE_LOG(LogLibraryInteraction, Warning,
			TEXT("%s cannot drop to world: no authority or actor is still attached to a carry target."),
			*GetNameSafe(this));
		return false;
	}

	UPrimitiveComponent* ObjectPrimitive =
		Cast<UPrimitiveComponent>(ObjectMesh);
	if (!IsValid(ObjectPrimitive))
	{
		UE_LOG(LogLibraryInteraction, Error,
			TEXT("%s cannot drop to world: ObjectMesh is not a valid primitive component."),
			*GetNameSafe(this));
		return false;
	}

	SetOwner(nullptr);
	ObjectPrimitive->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ObjectPrimitive->SetEnableGravity(true);
	ObjectPrimitive->SetSimulatePhysics(true);
	ObjectPrimitive->SetPhysicsLinearVelocity(InitialVelocity);
	ObjectPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);

	bDroppedPhysicsActive = true;
	TimeBelowSettleSpeed = 0.0f;

	UE_LOG(
		LogLibraryInteraction,
		Log,
		TEXT("%s dropped into the world with initial velocity %s; physics enabled."),
		*GetNameSafe(this),
		*InitialVelocity.ToString()
	);
	return true;
}
