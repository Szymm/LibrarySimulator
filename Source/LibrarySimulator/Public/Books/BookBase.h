// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Interaction/PickableItemBase.h"
#include "BookBase.generated.h"

class ABookshelfBase;
class UTextRenderComponent;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EBookState : uint8
{
	Dropped,
	Held,
	OnShelf
};

UENUM(BlueprintType)
enum class EBookWidthAxis : uint8
{
	X,
	Y,
	Z
};

UCLASS(Blueprintable)
class LIBRARYSIMULATOR_API ABookBase : public APickableItemBase
{
	GENERATED_BODY()
public:
	ABookBase();
	/** Server-only reservation for a single pickup operation. */
	bool TryReservePickup(const FGuid& Operation);
	void ReleasePickupReservation(const FGuid& Operation);
	bool OwnsPickupReservation(const FGuid& Operation) const;
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual bool BeginCarry(USceneComponent* HoldPoint) override;
	virtual bool DropToWorld(const FVector& InitialVelocity) override;
	virtual bool InitializeFromInventoryItem(const ULibInventoryItemInstance* Item) override;
	virtual bool QueryInteraction_Implementation(const FInteractionContext& Context, FInteractionOption& OutOption) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UFUNCTION(BlueprintPure, Category="Book")
	int32 GetBookWidthUnits() const;

	UFUNCTION(BlueprintPure, Category="Book")
	EBookState GetBookState() const { return BookState; }
	EBookWidthAxis GetWidthAxis() const { return WidthAxis; }
	FTransform GetBookMeshRelativeTransform() const;
	float GetNativeBookWidth() const;
	FVector GetNativeBookActorScale() const;
	FBox GetBookBoundsInShelf(int32 WidthUnits, const FRotator& Rotation) const;
	UMaterialInterface* GetBookSurfaceMaterial() const { return BookSurfaceMaterial; }
	/** Local presentation only. The authoritative actor and collision stay in place. */
	void SetShelfFocused(bool bFocused);
	bool GetShelfFocusOutline(FVector& Center, FVector& Extent, FQuat& Rotation) const;

	// Server-only shelf placement. The transform describes the actor origin.
	void PlaceOnShelf(ABookshelfBase* Shelf, const FTransform& Transform);
	bool PlaceFromHands(ABookshelfBase* Shelf, const FTransform& Transform);
	FGameplayTagContainer GetBookGenres() const;
	/** World transform of the right-hand grip. Configure on the book Blueprint. */
	FTransform GetRightGripWorldTransform() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Book|Grip")
	FName RightGripSocket = NAME_None;

	/** Used in mesh local space when no matching socket exists. */
	UPROPERTY(EditDefaultsOnly, Category="Book|Grip")
	FTransform RightGripLocal = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category="Book|Dimensions")
	EBookWidthAxis WidthAxis = EBookWidthAxis::Y;

	UPROPERTY(VisibleAnywhere, Category="Book|Appearance")
	TObjectPtr<UTextRenderComponent> SpineTitle;

	/** Applied to every material slot for a consistent cover and spine. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Book|Appearance")
	TObjectPtr<UMaterialInterface> BookSurfaceMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Book|Appearance")
	FColor SpineTitleColor = FColor(255, 248, 232);

	UPROPERTY(EditDefaultsOnly, Category="Book|Appearance")
	bool bSpineOnPositiveX = false;

	UPROPERTY(EditDefaultsOnly, Category="Book|Appearance", meta=(ClampMin="0.01"))
	float SpineTitleSize = 1.5f;

	UPROPERTY(ReplicatedUsing=OnRep_BookState, BlueprintReadOnly, Category="Book")
	EBookState BookState = EBookState::Dropped;

	UFUNCTION()
	void OnRep_BookState();
	virtual void OnRep_ItemIdentity() override;
	void ApplyBookAppearance();
	void ApplyBookSurface();
	void UpdateSpineTitle();

private:
	FGuid PickupReservation;
	TWeakObjectPtr<ABookshelfBase> CurrentShelf;
	FVector OriginalMeshScale = FVector::OneVector;
	bool bAppearanceReady = false;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FocusMesh;
	FVector SpineRelativeLocation = FVector::ZeroVector;
};
