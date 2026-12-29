#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableBase.h"
#include "DoorBase.generated.h"

UENUM(BlueprintType)
enum class EDoorState : uint8
{
    Closed,
    OpeningFront,
    ClosingFront,
    OpenedFront,
    OpeningBack,
    ClosingBack,
    OpenedBack
};

USTRUCT(BlueprintType)
struct FDoorReplicatedState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Door")
    EDoorState State = EDoorState::Closed;

    UPROPERTY(BlueprintReadOnly, Category = "Door")
    float MovementStartTime = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Door")
    float MovementDuration = 1.f;
};

/** Server owns door state. Blueprints present it using a Timeline or other visuals. */
UCLASS(Blueprintable)
class LIBRARYSIMULATOR_API ADoorBase : public AInteractableBase
{
    GENERATED_BODY()

public:
    ADoorBase();

    virtual bool QueryInteraction_Implementation(
        const FInteractionContext& Context, FInteractionOption& OutOption) override;
    virtual bool HandleInteraction_Implementation(
        const FInteractionContext& Context, const FInteractionOption& Option) override;

    /** Position on a normalized 0 (closed) to 1 (open) animation curve. */
    UFUNCTION(BlueprintPure, Category = "Door")
    float GetDoorPlaybackPosition() const;

    UFUNCTION(BlueprintPure, Category = "Door")
    FDoorReplicatedState GetDoorState() const { return DoorState; }

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(ReplicatedUsing = OnRep_DoorState, BlueprintReadOnly, Category = "Door")
    FDoorReplicatedState DoorState;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.01"))
    float MovementDuration = 2.f;

    /** A closed door requires this held item variant. None means no key is required. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door|Lock")
    FName RequiredDoorKeyVariantId = NAME_None;

    /** Called on the server and on clients when presentation should be updated.
     * Read GetDoorPlaybackPosition to seek the local Timeline.
     */
    UFUNCTION(BlueprintImplementableEvent, Category = "Door")
    void OnDoorStateChanged();

private:
    UFUNCTION()
    void OnRep_DoorState();

    float GetDoorServerTime() const;
    bool IsDoorMoving() const;
    bool HasRequiredKey(const FInteractionContext& Context) const;
    void FinishDoorMovement();
    void SetDoorState(EDoorState NewState);
    FTimerHandle MovementTimer;
};
