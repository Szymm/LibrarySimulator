// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Books/BookBase.h"
#include "Books/BookshelfBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/InventoryItemVariantData.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Net/UnrealNetwork.h"
#include "Character/PlayerCharacter.h"
#include "Interaction/CarryComponent.h"

ABookBase::ABookBase()
{
	bRestrictActionsWhileHeld = true;
	AllowedActionsWhileHeld = { ELibraryInteractionType::Give, ELibraryInteractionType::Drop, ELibraryInteractionType::Place };
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(
		TEXT("/Game/Inventory/Items/Book/M_BookLightBrown_Unlit.M_BookLightBrown_Unlit"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TextMaterial(
		TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
	BookSurfaceMaterial = Surface.Object;
	SpineTitle = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpineTitle"));
	SpineTitle->SetupAttachment(SceneRoot);
	SpineTitle->SetHorizontalAlignment(EHTA_Center);
	SpineTitle->SetVerticalAlignment(EVRTA_TextCenter);
	SpineTitle->SetTextRenderColor(SpineTitleColor);
	SpineTitle->SetTextMaterial(TextMaterial.Object);
	SpineTitle->SetVisibility(false);
}

FTransform ABookBase::GetRightGripWorldTransform() const
{
	if (!ObjectMesh) return GetActorTransform();
	if (!RightGripSocket.IsNone() && ObjectMesh->DoesSocketExist(RightGripSocket))
		return ObjectMesh->GetSocketTransform(RightGripSocket, RTS_World);
	return RightGripLocal * ObjectMesh->GetComponentTransform();
}

void ABookBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyBookSurface();
}

void ABookBase::ApplyBookSurface()
{
	if (!ObjectMesh || !BookSurfaceMaterial) return;
	for (int32 Index = 0; Index < ObjectMesh->GetNumMaterials(); ++Index)
		ObjectMesh->SetMaterial(Index, BookSurfaceMaterial);
}

void ABookBase::BeginPlay()
{
	Super::BeginPlay();
	if (ObjectMesh) OriginalMeshScale = ObjectMesh->GetRelativeScale3D();
	bAppearanceReady = true;
	ApplyBookAppearance();
}

int32 ABookBase::GetBookWidthUnits() const
{
	const UDataTable* Table = InventoryItemDefinition
		? InventoryItemDefinition->VariantDataTable : nullptr;
	const FLibInventoryItemVariantData* Row = Table && !ItemVariantId.IsNone()
		? Table->FindRow<FLibInventoryItemVariantData>(ItemVariantId, TEXT("BookWidth"), false) : nullptr;
	return Row ? FMath::Max(1, Row->BookWidthUnits) : 1;
}

FGameplayTagContainer ABookBase::GetBookGenres() const
{
	const UDataTable* Table = InventoryItemDefinition ? InventoryItemDefinition->VariantDataTable : nullptr;
	const auto* Row = Table && !ItemVariantId.IsNone()
		? Table->FindRow<FLibInventoryItemVariantData>(ItemVariantId, TEXT("BookGenre"), false) : nullptr;
	return Row ? Row->VariantTags : FGameplayTagContainer();
}

bool ABookBase::PlaceFromHands(ABookshelfBase* Shelf, const FTransform& Transform)
{
	if (!HasAuthority() || !IsValid(Shelf) || BookState != EBookState::Held || !IsValid(CarryTarget)) return false;
	APlayerCharacter* Character = Cast<APlayerCharacter>(CarryTarget->GetOwner());
	UCarryComponent* Carry = Character ? Character->GetCarryComponent() : nullptr;
	if (!Carry || Carry->GetHeldItem() != this) return false;
	EndReceiverHoldPreview();
	CarryTarget = nullptr;
	SetOwner(nullptr);
	PlaceOnShelf(Shelf, Transform);
	Carry->ClearHeldItem(this);
	return true;
}

bool ABookBase::TryReservePickup(const FGuid& Operation)
{
	if (!HasAuthority() || !Operation.IsValid() || PickupReservation.IsValid()
		|| BookState == EBookState::Held) return false;
	PickupReservation = Operation;
	return true;
}

void ABookBase::ReleasePickupReservation(const FGuid& Operation)
{
	if (HasAuthority() && PickupReservation == Operation) PickupReservation.Invalidate();
}

bool ABookBase::OwnsPickupReservation(const FGuid& Operation) const
{
	return Operation.IsValid() && PickupReservation == Operation;
}

FTransform ABookBase::GetBookMeshRelativeTransform() const
{
	return ObjectMesh ? ObjectMesh->GetRelativeTransform() : FTransform::Identity;
}

float ABookBase::GetNativeBookWidth() const
{
	const ABookBase* Defaults = GetClass()->GetDefaultObject<ABookBase>();
	if (!Defaults || !Defaults->ObjectMesh || !Defaults->ObjectMesh->GetStaticMesh()) return 0.f;
	const int32 Axis = WidthAxis == EBookWidthAxis::X ? 0 : WidthAxis == EBookWidthAxis::Y ? 1 : 2;
	const FVector Size = Defaults->ObjectMesh->GetStaticMesh()->GetBoundingBox().GetSize();
	return Size[Axis] * FMath::Abs(Defaults->ObjectMesh->GetRelativeScale3D()[Axis]);
}

FVector ABookBase::GetNativeBookActorScale() const
{
	const ABookBase* Defaults = GetClass()->GetDefaultObject<ABookBase>();
	return Defaults && Defaults->GetRootComponent()
		? Defaults->GetRootComponent()->GetRelativeScale3D() : FVector::OneVector;
}

FBox ABookBase::GetBookBoundsInShelf(int32 WidthUnits, const FRotator& Rotation) const
{
	const ABookBase* Defaults = GetClass()->GetDefaultObject<ABookBase>();
	if (!Defaults || !Defaults->ObjectMesh || !Defaults->ObjectMesh->GetStaticMesh())
		return FBox(ForceInit);
	FTransform MeshTransform = Defaults->ObjectMesh->GetRelativeTransform();
	FVector Scale = MeshTransform.GetScale3D();
	const int32 Axis = WidthAxis == EBookWidthAxis::X ? 0 : WidthAxis == EBookWidthAxis::Y ? 1 : 2;
	Scale[Axis] *= FMath::Max(1, WidthUnits);
	MeshTransform.SetScale3D(Scale);
	// Blueprint defaults may scale the root separately from the mesh component.
	const FTransform ActorTransform(Rotation.Quaternion(), FVector::ZeroVector, GetNativeBookActorScale());
	return Defaults->ObjectMesh->GetStaticMesh()->GetBoundingBox().TransformBy(
		MeshTransform * ActorTransform);
}

void ABookBase::ApplyBookAppearance()
{
	if (!bAppearanceReady || !ObjectMesh) return;
	const UDataTable* Table = InventoryItemDefinition
		? InventoryItemDefinition->VariantDataTable : nullptr;
	const FLibInventoryItemVariantData* Row = Table && !ItemVariantId.IsNone()
		? Table->FindRow<FLibInventoryItemVariantData>(ItemVariantId, TEXT("BookAppearance"), false) : nullptr;
	if (Row && Row->WorldMesh) ObjectMesh->SetStaticMesh(Row->WorldMesh);
	UStaticMesh* Mesh = ObjectMesh->GetStaticMesh();
	if (!Mesh) return;
	const FVector Size = Mesh->GetBoundingBox().GetSize();
	FVector Scale = OriginalMeshScale;
	const int32 Axis = WidthAxis == EBookWidthAxis::X ? 0 : WidthAxis == EBookWidthAxis::Y ? 1 : 2;
	if (Size[Axis] > UE_SMALL_NUMBER)
		Scale[Axis] = FMath::Sign(Scale[Axis]) * GetNativeBookWidth() * GetBookWidthUnits() / Size[Axis];
	ObjectMesh->SetRelativeScale3D(Scale);
	ApplyBookSurface();
	UpdateSpineTitle();
}

void ABookBase::UpdateSpineTitle()
{
	if (!SpineTitle || !ObjectMesh || !ObjectMesh->GetStaticMesh()) return;
	const UDataTable* Table = InventoryItemDefinition ? InventoryItemDefinition->VariantDataTable : nullptr;
	const auto* Row = Table && !ItemVariantId.IsNone()
		? Table->FindRow<FLibInventoryItemVariantData>(ItemVariantId, TEXT("SpineTitle"), false) : nullptr;
	const FBox Bounds = ObjectMesh->GetStaticMesh()->GetBoundingBox();
	const FVector Center = Bounds.GetCenter();
	const float Side = bSpineOnPositiveX ? Bounds.Max.X : Bounds.Min.X;
	const FVector MeshLocation(Side + (bSpineOnPositiveX ? 0.02f : -0.02f), Center.Y, Center.Z);
	const FTransform MeshTransform = ObjectMesh->GetRelativeTransform();
	if (SpineTitle->GetAttachParent() != SceneRoot)
		SpineTitle->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepRelativeTransform);
	SpineRelativeLocation = MeshTransform.TransformPosition(MeshLocation);
	SpineTitle->SetRelativeLocation(SpineRelativeLocation);
	SpineTitle->SetRelativeRotation(MeshTransform.GetRotation() *
		FRotator(0.f, bSpineOnPositiveX ? 0.f : 180.f, 90.f).Quaternion());
	// Width variants scale the mesh's thickness. Keep text at the base mesh scale.
	const ABookBase* Defaults = GetClass()->GetDefaultObject<ABookBase>();
	const float TextScale = Defaults && Defaults->ObjectMesh
		? FMath::Abs(Defaults->ObjectMesh->GetRelativeScale3D().X) : 1.f;
	SpineTitle->SetRelativeScale3D(FVector(TextScale));
	SpineTitle->SetWorldSize(SpineTitleSize);
	SpineTitle->SetTextRenderColor(SpineTitleColor);
	SpineTitle->SetText(Row ? Row->DisplayName : FText::GetEmpty());
	SpineTitle->SetVisibility(BookState == EBookState::OnShelf && Row && !Row->DisplayName.IsEmpty());
}

bool ABookBase::QueryInteraction_Implementation(const FInteractionContext& Context, FInteractionOption& OutOption)
{
	const bool bResult = Super::QueryInteraction_Implementation(Context, OutOption);
	if (!bResult || OutOption.InteractionType != ELibraryInteractionType::PickUp) return bResult;
	const UDataTable* Table = InventoryItemDefinition ? InventoryItemDefinition->VariantDataTable : nullptr;
	const auto* Row = Table && !ItemVariantId.IsNone()
		? Table->FindRow<FLibInventoryItemVariantData>(ItemVariantId, TEXT("BookPrompt"), false) : nullptr;
	if (Row)
	{
		OutOption.ObjectPrompt = FText::Format(NSLOCTEXT("Book", "Prompt", "{0}\n{1}"),
			Row->Creator, Row->DisplayName);
	}
	return bResult;
}

void ABookBase::SetShelfFocused(bool bFocused)
{
	if (!bFocused || BookState != EBookState::OnShelf || !ObjectMesh || !ObjectMesh->GetStaticMesh())
	{
		if (FocusMesh) FocusMesh->DestroyComponent();
		FocusMesh = nullptr;
		if (ObjectMesh) ObjectMesh->SetVisibility(true, false);
		if (SpineTitle) SpineTitle->SetRelativeLocation(SpineRelativeLocation);
		return;
	}
	if (FocusMesh) return;
	FocusMesh = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	FocusMesh->SetupAttachment(SceneRoot);
	FocusMesh->SetStaticMesh(ObjectMesh->GetStaticMesh());
	FocusMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 Index = 0; Index < ObjectMesh->GetNumMaterials(); ++Index)
		FocusMesh->SetMaterial(Index, ObjectMesh->GetMaterial(Index));
	FocusMesh->RegisterComponent();
	FTransform Preview = ObjectMesh->GetComponentTransform();
	const float Distance = GetNativeBookWidth() * GetBookWidthUnits() * GetActorScale3D().GetAbsMax() / 3.f;
	const FVector Offset = -GetActorForwardVector() * Distance;
	Preview.AddToTranslation(Offset);
	FocusMesh->SetWorldTransform(Preview);
	ObjectMesh->SetVisibility(false, false);
	if (SpineTitle) SpineTitle->SetWorldLocation(SpineTitle->GetComponentLocation() + Offset);
}

bool ABookBase::GetShelfFocusOutline(FVector& Center, FVector& Extent, FQuat& Rotation) const
{
	if (!FocusMesh || !FocusMesh->GetStaticMesh()) return false;
	const FBox Bounds = FocusMesh->GetStaticMesh()->GetBoundingBox();
	const FTransform Transform = FocusMesh->GetComponentTransform();
	Center = Transform.TransformPosition(Bounds.GetCenter());
	Extent = Bounds.GetExtent() * Transform.GetScale3D().GetAbs();
	Rotation = Transform.GetRotation();
	return true;
}

bool ABookBase::InitializeFromInventoryItem(const ULibInventoryItemInstance* Item)
{
	if (!Super::InitializeFromInventoryItem(Item)) return false;
	ApplyBookAppearance();
	return true;
}

bool ABookBase::BeginCarry(USceneComponent* HoldPoint)
{
	if (!Super::BeginCarry(HoldPoint)) return false;
	SetShelfFocused(false);
	if (CurrentShelf.IsValid()) CurrentShelf->ReleaseBook(this);
	CurrentShelf.Reset();
	BookState = EBookState::Held;
	ForceNetUpdate();
	return true;
}

bool ABookBase::DropToWorld(const FVector& Velocity)
{
	if (!Super::DropToWorld(Velocity)) return false;
	BookState = EBookState::Dropped;
	ForceNetUpdate();
	return true;
}

void ABookBase::PlaceOnShelf(ABookshelfBase* Shelf, const FTransform& Transform)
{
	if (!HasAuthority() || !IsValid(Shelf)) return;
	CurrentShelf = Shelf;
	if (ObjectMesh) ObjectMesh->SetSimulatePhysics(false);
	SetActorTransform(Transform);
	AttachToActor(Shelf, FAttachmentTransformRules::KeepWorldTransform);
	BookState = EBookState::OnShelf;
	ApplyBookAppearance();
	ForceNetUpdate();
}

void ABookBase::OnRep_BookState()
{
	if (BookState != EBookState::OnShelf) SetShelfFocused(false);
	ApplyBookAppearance();
}
void ABookBase::OnRep_ItemIdentity()
{
	Super::OnRep_ItemIdentity();
	ApplyBookAppearance();
}

void ABookBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABookBase, BookState);
}
