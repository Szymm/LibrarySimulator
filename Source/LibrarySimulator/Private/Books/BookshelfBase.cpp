// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Books/BookshelfBase.h"
#include "Books/BookBase.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Interaction/LibInteractionCollisionComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Inventory/InventoryItemVariantData.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Net/UnrealNetwork.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "Bookshelf"

ABookshelfBase::ABookshelfBase()
{
	bReplicates = true;
	ShelfRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ShelfRoot"));
	SetRootComponent(ShelfRoot);
	SceneRoot->SetupAttachment(ShelfRoot);
	ObjectMesh->SetStaticMesh(nullptr);
	ObjectMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LibInteractionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShelfMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShelfMesh"));
	ShelfMesh->SetupAttachment(ShelfRoot);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	BoardMesh = Cube.Object;
	Rows.SetNum(3);
}

bool ABookshelfBase::BuildPlan(TArray<FBookShelfPlanEntry>& Plan, FText& Error) const
{
	Plan.Reset();
	Error = FText::GetEmpty();
	const UDataTable* Table = BookDefinition ? BookDefinition->VariantDataTable : nullptr;
	const FGameplayTag GenreRoot = FGameplayTag::RequestGameplayTag(TEXT("BookGenre"), false);
	if (Rows.IsEmpty() || GetUnitWidth() <= 0 || GetRowHeight() <= 0 || GetRowDepth() <= 0)
	{
		Error = LOCTEXT("Dimensions", "Shelf dimensions and row count must be positive.");
		return false;
	}
	if (!Table || Table->GetRowStruct() != FLibInventoryItemVariantData::StaticStruct())
	{
		Error = LOCTEXT("Catalog", "Assign a book definition with a compatible catalog.");
		return false;
	}
	TArray<FName> Names = Table->GetRowNames();
	Names.Sort(FNameLexicalLess());
	FRandomStream Random(RandomSeed);
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		const FBookShelfRow& Row = Rows[RowIndex];
		auto Fail = [&Error, RowIndex](const FText& Message)
		{
			Error = FText::Format(LOCTEXT("RowError", "Row {0} — {1}"),
				FText::AsNumber(RowIndex), Message);
			return false;
		};
		if (Row.CapacityUnits <= 0 || Row.StartingBookCount < 0 ||
			!GenreRoot.IsValid() || !Row.Genre.IsValid() || !Row.Genre.MatchesTag(GenreRoot))
			return Fail(LOCTEXT("RowConfig", "Set a BookGenre tag, positive capacity and a nonnegative book count."));
		TArray<FBookShelfPlanEntry> Candidates;
		int32 MinWidth = MAX_int32;
		for (FName Name : Names)
		{
			const auto* Data = Table->FindRow<FLibInventoryItemVariantData>(Name, TEXT("ShelfPlan"), false);
			if (!Data || Data->BookWidthUnits < 1 || !Data->VariantTags.HasTag(Row.Genre)) continue;
			FBookShelfPlanEntry& Candidate = Candidates.AddDefaulted_GetRef();
			Candidate.Variant = Name;
			Candidate.WidthUnits = Data->BookWidthUnits;
			MinWidth = FMath::Min(MinWidth, Candidate.WidthUnits);
		}
		if (Row.StartingBookCount == 0) continue;
		if (Candidates.IsEmpty() || int64(MinWidth) * Row.StartingBookCount > Row.CapacityUnits)
			return Fail(LOCTEXT("NoSpace", "The requested number of matching books cannot fit."));
		int32 Used = 0;
		for (int32 Index = 0; Index < Row.StartingBookCount; ++Index)
		{
			const int32 RemainingBooks = Row.StartingBookCount - Index - 1;
			const int32 MaxWidth = Row.CapacityUnits - Used - RemainingBooks * MinWidth;
			TArray<int32> Fits;
			for (int32 C = 0; C < Candidates.Num(); ++C)
				if (Candidates[C].WidthUnits <= MaxWidth) Fits.Add(C);
			if (Fits.IsEmpty()) return Fail(LOCTEXT("NoFit", "No remaining book fits."));
			FBookShelfPlanEntry Entry = Candidates[Fits[Random.RandRange(0, Fits.Num() - 1)]];
			Entry.Row = RowIndex;
			Entry.StartUnit = Used;
			Used += Entry.WidthUnits;
			Plan.Add(Entry);
		}
	}
	return true;
}

FTransform ABookshelfBase::BookTransform(int32 Row, int32 Start, int32 Width) const
{
	const FBox Bounds = GetReferenceBookBounds(Width);
	const FVector Center = Bounds.IsValid ? Bounds.GetCenter() : FVector::ZeroVector;
	const float Bottom = Bounds.IsValid ? Bounds.Min.Z : 0.f;
	const FVector Position = FirstRowOrigin + FVector((Start + Width * 0.5f) * GetUnitPitch()
		- FMath::Max(0.f, BookSpacing) * 0.5f - Center.X,
		-Center.Y, Row * GetRowHeight() - Bottom) + BookOffset;
	const ABookBase* Defaults = BookClass ? BookClass->GetDefaultObject<ABookBase>() : nullptr;
	const FVector BookScale = Defaults ? Defaults->GetNativeBookActorScale() : FVector::OneVector;
	return FTransform(BookRotation.Quaternion(), Position, BookScale) * GetActorTransform();
}

FBox ABookshelfBase::GetReferenceBookBounds(int32 WidthUnits) const
{
	const ABookBase* Defaults = BookClass ? BookClass->GetDefaultObject<ABookBase>() : nullptr;
	return Defaults ? Defaults->GetBookBoundsInShelf(WidthUnits, BookRotation) : FBox(ForceInit);
}

float ABookshelfBase::GetUnitWidth() const
{
	const FBox Bounds = GetReferenceBookBounds();
	return Bounds.IsValid ? Bounds.GetSize().X : 0.f;
}

float ABookshelfBase::GetUnitPitch() const
{
	return GetUnitWidth() + FMath::Max(0.f, BookSpacing);
}

float ABookshelfBase::GetShelfWidth(int32 Units) const
{
	return Units > 0 ? Units * GetUnitPitch() - FMath::Max(0.f, BookSpacing) : 0.f;
}

float ABookshelfBase::GetRowHeight() const
{
	const FBox Bounds = GetReferenceBookBounds();
	if (!bFitRowsToBook || !Bounds.IsValid) return RowHeight;
	// Row height is the distance between board surfaces. Reserve the board
	// thickness so the next board cannot intersect the books below it.
	const float Board = bBuildSimpleFrame && BoardMesh && !ShelfMesh->GetStaticMesh()
		? FMath::Max(BoardThickness, 0.1f) : 0.f;
	return Bounds.GetSize().Z + HeightClearance + Board;
}

float ABookshelfBase::GetRowDepth() const
{
	const FBox Bounds = GetReferenceBookBounds();
	return bFitRowsToBook && Bounds.IsValid ? Bounds.GetSize().Y + DepthClearance : RowDepth;
}

void ABookshelfBase::ClearGenerated()
{
	for (USceneComponent* Component : GeneratedComponents)
		if (IsValid(Component)) Component->DestroyComponent();
	GeneratedComponents.Reset();
}

void ABookshelfBase::BuildGuides(const TArray<FBookShelfPlanEntry>& Plan, bool bPreviewBooks)
{
	ClearGenerated();
	const float UnitWidth = GetUnitWidth();
	const float EffectiveHeight = GetRowHeight();
	const float EffectiveDepth = GetRowDepth();
	if (bBuildSimpleFrame && BoardMesh && !ShelfMesh->GetStaticMesh() && !Rows.IsEmpty())
	{
		int32 MaxUnits = 1;
		for (const FBookShelfRow& Row : Rows) MaxUnits = FMath::Max(MaxUnits, Row.CapacityUnits);
		const float Width = GetShelfWidth(MaxUnits);
		const float Height = Rows.Num() * EffectiveHeight;
		const float Thickness = FMath::Max(BoardThickness, 0.1f);
		const FVector MeshSize = BoardMesh->GetBoundingBox().GetSize();
		auto AddBoard = [this, MeshSize](const FVector& Center, const FVector& Size)
		{
			UStaticMeshComponent* Board = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
			Board->SetupAttachment(ShelfRoot);
			Board->SetStaticMesh(BoardMesh);
			if (BoardMaterial) Board->SetMaterial(0, BoardMaterial);
			Board->SetRelativeLocation(Center);
			Board->SetRelativeScale3D(Size / MeshSize.ComponentMax(FVector(0.01f)));
			Board->SetCollisionProfileName(TEXT("BlockAll"));
			Board->RegisterComponent();
			GeneratedComponents.Add(Board);
		};
		for (int32 R = 0; R <= Rows.Num(); ++R)
			AddBoard(FirstRowOrigin + FVector(Width * .5f, 0, R * EffectiveHeight - Thickness * .5f),
				FVector(Width + Thickness * 2, EffectiveDepth, Thickness));
		AddBoard(FirstRowOrigin + FVector(-Thickness * .5f, 0, Height * .5f),
			FVector(Thickness, EffectiveDepth, Height));
		AddBoard(FirstRowOrigin + FVector(Width + Thickness * .5f, 0, Height * .5f),
			FVector(Thickness, EffectiveDepth, Height));
		if (bBuildBackPanel)
			AddBoard(FirstRowOrigin + FVector(Width * .5f, EffectiveDepth * .5f + Thickness * .5f, Height * .5f),
				FVector(Width + Thickness * 2.f, Thickness, Height));
	}
	for (int32 R = 0; R < Rows.Num(); ++R)
	{
		const FBookShelfRow& Row = Rows[R];
		for (int32 Unit = 0; Unit < FMath::Max(0, Row.CapacityUnits); ++Unit)
		{
			UBoxComponent* Box = NewObject<UBoxComponent>(this, NAME_None, RF_Transient);
			Box->SetupAttachment(ShelfRoot);
			Box->SetRelativeLocation(FirstRowOrigin + FVector((Unit + 0.5f) * GetUnitPitch()
				- FMath::Max(0.f, BookSpacing) * 0.5f, 0,
				(R + 0.5f) * EffectiveHeight));
			// Keep the interaction face behind the spines so books remain selectable.
			Box->SetBoxExtent(FVector(UnitWidth, EffectiveDepth * 0.75f, EffectiveHeight) * 0.5f);
			Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Box->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Box->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			Box->SetHiddenInGame(true);
			Box->RegisterComponent();
			GeneratedComponents.Add(Box);
		}
		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		Label->SetupAttachment(ShelfRoot);
		Label->SetRelativeLocation(FirstRowOrigin + FVector(0, -EffectiveDepth * 0.5f - 0.1f, R * EffectiveHeight));
		Label->SetRelativeRotation(FRotator(0, -90, 0));
		Label->SetWorldSize(FMath::Max(0.1f, EffectiveHeight * 0.12f));
		FString Genre = Row.Genre.ToString();
		Genre.RemoveFromStart(TEXT("BookGenre."));
		Label->SetText(Row.GenreLabel.IsEmpty() ? FText::FromString(Genre) : Row.GenreLabel);
		Label->RegisterComponent();
		GeneratedComponents.Add(Label);
	}
	if (!bPreviewBooks || !BookClass || !BookDefinition || !BookDefinition->VariantDataTable) return;
	const ABookBase* Defaults = BookClass ? BookClass->GetDefaultObject<ABookBase>() : nullptr;
	const EBookWidthAxis Axis = Defaults ? Defaults->GetWidthAxis() : EBookWidthAxis::Y;
	for (const FBookShelfPlanEntry& Entry : Plan)
	{
		const auto* Data = BookDefinition->VariantDataTable->FindRow<FLibInventoryItemVariantData>(
			Entry.Variant, TEXT("ShelfPreview"), false);
		UStaticMesh* Mesh = Data && Data->WorldMesh ? Data->WorldMesh.Get() : PreviewBookMesh.Get();
		if (!Mesh) continue;
		UStaticMeshComponent* Preview = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Preview->SetupAttachment(ShelfRoot);
		Preview->SetStaticMesh(Mesh);
		if (Defaults && Defaults->GetBookSurfaceMaterial())
			for (int32 MaterialIndex = 0; MaterialIndex < Preview->GetNumMaterials(); ++MaterialIndex)
				Preview->SetMaterial(MaterialIndex, Defaults->GetBookSurfaceMaterial());
		FTransform MeshLocal = Defaults ? Defaults->GetBookMeshRelativeTransform() : FTransform::Identity;
		FVector Scale = MeshLocal.GetScale3D();
		const int32 I = Axis == EBookWidthAxis::X ? 0 : Axis == EBookWidthAxis::Y ? 1 : 2;
		const float Size = Mesh->GetBoundingBox().GetSize()[I];
		if (Size > UE_SMALL_NUMBER)
			Scale[I] = FMath::Sign(Scale[I]) * Defaults->GetNativeBookWidth() * Entry.WidthUnits / Size;
		MeshLocal.SetScale3D(Scale);
		Preview->SetRelativeTransform(MeshLocal *
			BookTransform(Entry.Row, Entry.StartUnit, Entry.WidthUnits).GetRelativeTransform(GetActorTransform()));
		Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Preview->RegisterComponent();
		GeneratedComponents.Add(Preview);
	}
}

void ABookshelfBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		TArray<FBookShelfPlanEntry> Plan;
		FText Error;
		if (!BuildPlan(Plan, Error)) Plan.Reset();
		BuildGuides(Plan, true);
	}
#endif
}

void ABookshelfBase::BeginPlay()
{
	Super::BeginPlay();
	TArray<FBookShelfPlanEntry> Plan;
	FText Error;
	const bool bValid = BuildPlan(Plan, Error);
	BuildGuides(Plan, false);
	if (!HasAuthority()) return;
	if (!bValid || (!Plan.IsEmpty() && !BookClass))
	{
		UE_LOG(LogTemp, Error, TEXT("%s cannot generate books: %s"), *GetName(), *Error.ToString());
		return;
	}
	SpawnStartingBooks(Plan);
}

void ABookshelfBase::SpawnStartingBooks(const TArray<FBookShelfPlanEntry>& Plan)
{
	for (const FBookShelfPlanEntry& Entry : Plan)
	{
		const FTransform Transform = BookTransform(Entry.Row, Entry.StartUnit, Entry.WidthUnits);
		ABookBase* Book = GetWorld()->SpawnActorDeferred<ABookBase>(BookClass, Transform, this,
			nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn, ESpawnActorScaleMethod::OverrideRootScale);
		if (!Book) continue;
		ULibInventoryItemInstance* Item = NewObject<ULibInventoryItemInstance>(this);
		Item->Initialize(BookDefinition, Entry.Variant);
		if (!Book->InitializeFromInventoryItem(Item))
		{
			Book->Destroy();
			continue;
		}
		Book->FinishSpawning(Transform);
		Book->PlaceOnShelf(this, Transform);
		FBookShelfPlacement& Placement = Placements.AddDefaulted_GetRef();
		Placement.Row = Entry.Row;
		Placement.StartUnit = Entry.StartUnit;
		Placement.WidthUnits = Entry.WidthUnits;
		Placement.Book = Book;
	}
	ForceNetUpdate();
}

bool ABookshelfBase::CanPlaceBook(int32 Row, int32 Start, int32 Width,
	const FGameplayTagContainer& Genres, FText& Reason) const
{
	return CanPlaceBookForOperation(Row, Start, Width, Genres, Reason, FGuid());
}

bool ABookshelfBase::CanPlaceBookForOperation(int32 Row, int32 Start, int32 Width,
	const FGameplayTagContainer& Genres, FText& Reason, const FGuid& Operation) const
{
	Reason = FText::GetEmpty();
	if (!Rows.IsValidIndex(Row) || Width < 1 || Start < 0 ||
		int64(Start) + Width > Rows[Row].CapacityUnits)
		Reason = LOCTEXT("Bounds", "The book does not fit in this space.");
	else if (!Genres.HasTag(Rows[Row].Genre))
		Reason = LOCTEXT("Genre", "Wrong Genre");
	else
	{
		for (const FBookShelfPlacement& P : Placements)
			if (P.Row == Row && Start < P.StartUnit + P.WidthUnits && P.StartUnit < Start + Width)
			{
				Reason = LOCTEXT("Occupied", "This space is occupied.");
				break;
			}
		if (Reason.IsEmpty())
		{
			for (const FPlacementReservation& R : Reservations)
			{
				if (R.Operation != Operation && R.Row == Row &&
					Start < R.Start + R.Width && R.Start < Start + Width)
				{
					Reason = LOCTEXT("Reserved", "This space is reserved.");
					break;
				}
			}
		}
	}
	return Reason.IsEmpty();
}

bool ABookshelfBase::ReservePlacement(const FInteractionContext& Context, const FGuid& Operation)
{
	ABookBase* Book = Cast<ABookBase>(Context.HeldItem);
	int32 Row = INDEX_NONE, Start = INDEX_NONE;
	FText Reason;
	if (!HasAuthority() || !Operation.IsValid() || !Book ||
		Reservations.ContainsByPredicate([&](const FPlacementReservation& R) { return R.Operation == Operation; }) ||
		!FindPlacement(Context, Row, Start, Reason)) return false;
	FPlacementReservation& R = Reservations.AddDefaulted_GetRef();
	R.Operation = Operation;
	R.Book = Book;
	R.Row = Row;
	R.Start = Start;
	R.Width = Book->GetBookWidthUnits();
	return true;
}

bool ABookshelfBase::CommitPlacement(const FInteractionContext& Context, const FGuid& Operation)
{
	if (!HasAuthority() || !Operation.IsValid() || !bIsInteractable) return false;
	const FPlacementReservation* Found = Reservations.FindByPredicate(
		[&](const FPlacementReservation& R) { return R.Operation == Operation; });
	if (!Found) return false;
	const FPlacementReservation R = *Found;
	ABookBase* Book = R.Book.Get();
	FText Reason;
	if (!Book || Context.HeldItem != Book || Book->GetBookWidthUnits() != R.Width ||
		!CanPlaceBookForOperation(R.Row, R.Start, R.Width, Book->GetBookGenres(), Reason, Operation) ||
		!Book->PlaceFromHands(this, BookTransform(R.Row, R.Start, R.Width))) return false;
	FBookShelfPlacement& Placement = Placements.AddDefaulted_GetRef();
	Placement.Row = R.Row;
	Placement.StartUnit = R.Start;
	Placement.WidthUnits = R.Width;
	Placement.Book = Book;
	ReleasePlacement(Operation);
	ForceNetUpdate();
	return true;
}

void ABookshelfBase::ReleasePlacement(const FGuid& Operation)
{
	if (HasAuthority() && Operation.IsValid())
		Reservations.RemoveAll([&](const FPlacementReservation& R) { return R.Operation == Operation; });
}

bool ABookshelfBase::FindPlacement(const FInteractionContext& Context, int32& Row, int32& Start, FText& Reason) const
{
	const ABookBase* Book = Cast<ABookBase>(Context.HeldItem);
	if (!Book || !Context.Instigator || GetUnitPitch() <= 0.f || GetRowHeight() <= 0.f) return false;
	const FTransform ShelfTransform = GetActorTransform();
	const FVector Eye = ShelfTransform.InverseTransformPosition(Context.Instigator->GetPawnViewLocation());
	const FVector Direction = ShelfTransform.InverseTransformVector(Context.Instigator->GetViewRotation().Vector());
	const float Front = FirstRowOrigin.Y - GetRowDepth() * 0.375f;
	if (Direction.Y <= UE_SMALL_NUMBER) return false;
	const float T = (Front - Eye.Y) / Direction.Y;
	if (T < 0.f) return false;
	const FVector Hit = Eye + Direction * T - FirstRowOrigin;
	Row = FMath::FloorToInt(Hit.Z / GetRowHeight());
	Start = FMath::FloorToInt((Hit.X + FMath::Max(0.f, BookSpacing) * 0.5f) / GetUnitPitch());
	return CanPlaceBook(Row, Start, Book->GetBookWidthUnits(), Book->GetBookGenres(), Reason);
}

bool ABookshelfBase::GetPlacementOutline(const FInteractionContext& Context, FVector& Center,
	FVector& Extent, FQuat& Rotation, bool& bAllowed) const
{
	const ABookBase* Book = Cast<ABookBase>(Context.HeldItem);
	if (!Book) return false;
	int32 Row = INDEX_NONE, Start = INDEX_NONE;
	FText Reason;
	bAllowed = FindPlacement(Context, Row, Start, Reason);
	const int32 Width = Book->GetBookWidthUnits();
	if (!Rows.IsValidIndex(Row) || Start < 0 || int64(Start) + Width > Rows[Row].CapacityUnits) return false;
	const FBox Bounds = GetReferenceBookBounds(Width);
	if (!Bounds.IsValid) return false;
	const FVector LocalCenter = FirstRowOrigin + BookOffset + FVector(
		(Start + Width * .5f) * GetUnitPitch() - FMath::Max(0.f, BookSpacing) * .5f,
		0.f, Row * GetRowHeight() + Bounds.GetSize().Z * .5f);
	const FTransform ShelfTransform = GetActorTransform();
	Center = ShelfTransform.TransformPosition(LocalCenter);
	Extent = Bounds.GetExtent() * ShelfTransform.GetScale3D().GetAbs();
	Rotation = ShelfTransform.GetRotation();
	return true;
}

bool ABookshelfBase::QueryInteraction_Implementation(const FInteractionContext& Context, FInteractionOption& OutOption)
{
	OutOption = FInteractionOption();
	if (!bIsInteractable || !Cast<ABookBase>(Context.HeldItem)) return false;
	int32 Row = INDEX_NONE, Start = INDEX_NONE;
	OutOption.InteractionType = ELibraryInteractionType::Place;
	OutOption.Subject = this;
	OutOption.bAvailable = FindPlacement(Context, Row, Start, OutOption.FeedbackMessage);
	if (!OutOption.bAvailable && OutOption.FeedbackMessage.IsEmpty())
		OutOption.FeedbackMessage = LOCTEXT("NoTarget", "Aim at a free shelf space.");
	if (!OutOption.bAvailable) OutOption.ObjectPrompt = OutOption.FeedbackMessage;
	return true;
}

bool ABookshelfBase::HandleInteraction_Implementation(const FInteractionContext& Context, const FInteractionOption& Option)
{
	ABookBase* Book = Cast<ABookBase>(Context.HeldItem);
	int32 Row = INDEX_NONE, Start = INDEX_NONE;
	FText Reason;
	if (!HasAuthority() || !bIsInteractable || Option.InteractionType != ELibraryInteractionType::Place
		|| !Book || !FindPlacement(Context, Row, Start, Reason)) return false;
	const int32 Width = Book->GetBookWidthUnits();
	if (!Book->PlaceFromHands(this, BookTransform(Row, Start, Width))) return false;
	FBookShelfPlacement& Placement = Placements.AddDefaulted_GetRef();
	Placement.Row = Row;
	Placement.StartUnit = Start;
	Placement.WidthUnits = Width;
	Placement.Book = Book;
	ForceNetUpdate();
	return true;
}

void ABookshelfBase::ReleaseBook(ABookBase* Book)
{
	if (!HasAuthority()) return;
	Placements.RemoveAll([Book](const FBookShelfPlacement& P) { return P.Book == Book; });
	if (Book && Book->GetAttachParentActor() == this)
		Book->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	ForceNetUpdate();
}

void ABookshelfBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABookshelfBase, Placements);
}

#if WITH_EDITOR
EDataValidationResult ABookshelfBase::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Parent = Super::IsDataValid(Context);
	TArray<FBookShelfPlanEntry> Plan;
	FText Error;
	if (!BuildPlan(Plan, Error)) Context.AddError(Error);
	if (!Plan.IsEmpty() && !BookClass)
		Context.AddError(LOCTEXT("BookClass", "Assign a Book Class."));
	return Context.GetNumErrors() > 0 || Parent == EDataValidationResult::Invalid
		? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif

#undef LOCTEXT_NAMESPACE
