// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableBase.h"
#include "GameplayTagContainer.h"
#include "BookshelfBase.generated.h"

class ABookBase;
class ULibInventoryItemDefinition;
class UBoxComponent;
class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;
class UTextRenderComponent;

USTRUCT(BlueprintType)
struct FBookShelfRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
	int32 CapacityUnits = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="BookGenre"))
	FGameplayTag Genre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0"))
	int32 StartingBookCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText GenreLabel;
};

USTRUCT(BlueprintType)
struct FBookShelfPlacement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 Row = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 StartUnit = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 WidthUnits = 1;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ABookBase> Book = nullptr;
};

struct FBookShelfPlanEntry
{
	int32 Row = 0;
	int32 StartUnit = 0;
	int32 WidthUnits = 1;
	FName Variant;
};

UCLASS(Blueprintable)
class LIBRARYSIMULATOR_API ABookshelfBase : public AInteractableBase
{
	GENERATED_BODY()
public:
	ABookshelfBase();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual bool QueryInteraction_Implementation(const FInteractionContext& Context, FInteractionOption& OutOption) override;
	virtual bool HandleInteraction_Implementation(const FInteractionContext& Context, const FInteractionOption& Option) override;
	/** Returns a local visual outline for the targeted placement, including rejected genres. */
	bool GetPlacementOutline(const FInteractionContext& Context, FVector& Center, FVector& Extent,
		FQuat& Rotation, bool& bAllowed) const;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UFUNCTION(BlueprintCallable, Category="Bookshelf")
	bool CanPlaceBook(int32 Row, int32 StartUnit, int32 WidthUnits,
		const FGameplayTagContainer& Genres, FText& Reason) const;

	void ReleaseBook(ABookBase* Book);
	bool ReservePlacement(const FInteractionContext& Context, const FGuid& Operation);
	bool CommitPlacement(const FInteractionContext& Context, const FGuid& Operation);
	void ReleasePlacement(const FGuid& Operation);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bookshelf")
	TObjectPtr<USceneComponent> ShelfRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bookshelf")
	TObjectPtr<UStaticMeshComponent> ShelfMesh;

	/** Simple frame is generated when no custom shelf mesh is assigned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Frame")
	bool bBuildSimpleFrame = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Frame")
	TObjectPtr<UStaticMesh> BoardMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Frame")
	TObjectPtr<UMaterialInterface> BoardMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Frame", meta=(ClampMin="0.1"))
	float BoardThickness = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Frame")
	bool bBuildBackPanel = true;

	/** Empty space between adjacent books, in shelf-local centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions", meta=(ClampMin="0.0"))
	float BookSpacing = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf")
	TArray<FBookShelfRow> Rows;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Catalog")
	TObjectPtr<ULibInventoryItemDefinition> BookDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Catalog")
	TSubclassOf<ABookBase> BookClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Preview")
	TObjectPtr<UStaticMesh> PreviewBookMesh;

	/** Derive row height and depth from the upright book Blueprint's mesh bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions")
	bool bFitRowsToBook = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions", meta=(ClampMin="0.0", EditCondition="bFitRowsToBook"))
	float HeightClearance = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions", meta=(ClampMin="0.0", EditCondition="bFitRowsToBook"))
	float DepthClearance = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions", meta=(ClampMin="0.1", EditCondition="!bFitRowsToBook"))
	float RowHeight = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions", meta=(ClampMin="0.1", EditCondition="!bFitRowsToBook"))
	float RowDepth = 20.f;

	/** Left edge of the first row, at floor level and centered in depth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions")
	FVector FirstRowOrigin = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions")
	FRotator BookRotation = FRotator(0.f, 90.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Dimensions")
	FVector BookOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bookshelf|Catalog")
	int32 RandomSeed = 12345;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Bookshelf")
	TArray<FBookShelfPlacement> Placements;

private:
	struct FPlacementReservation
	{
		FGuid Operation;
		TWeakObjectPtr<ABookBase> Book;
		int32 Row = INDEX_NONE;
		int32 Start = INDEX_NONE;
		int32 Width = 0;
	};
	TArray<FPlacementReservation> Reservations;
	bool CanPlaceBookForOperation(int32 Row, int32 Start, int32 Width,
		const FGameplayTagContainer& Genres, FText& Reason, const FGuid& Operation) const;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> GeneratedComponents;

	bool BuildPlan(TArray<FBookShelfPlanEntry>& Plan, FText& Error) const;
	bool FindPlacement(const FInteractionContext& Context, int32& Row, int32& Start, FText& Reason) const;
	float GetUnitWidth() const;
	float GetUnitPitch() const;
	float GetShelfWidth(int32 Units) const;
	float GetRowHeight() const;
	float GetRowDepth() const;
	FBox GetReferenceBookBounds(int32 WidthUnits = 1) const;
	FTransform BookTransform(int32 Row, int32 StartUnit, int32 Width) const;
	void ClearGenerated();
	void BuildGuides(const TArray<FBookShelfPlanEntry>& Plan, bool bPreviewBooks);
	void SpawnStartingBooks(const TArray<FBookShelfPlanEntry>& Plan);
};
