// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CarryComponent.generated.h"

class AActor;

UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API UCarryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCarryComponent();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	AActor* GetHeldItem() const;

	bool TrySetHeldItem(AActor* NewItem);
	void ClearHeldItem(AActor* Item);

	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps
	) const override;

protected:
	UFUNCTION()
	void OnRep_HeldItem();

	void NotifyInteractionStateChanged() const;

	UPROPERTY(ReplicatedUsing = OnRep_HeldItem, BlueprintReadOnly, Category = "Carry")
	TObjectPtr<AActor> HeldItem = nullptr;
};
