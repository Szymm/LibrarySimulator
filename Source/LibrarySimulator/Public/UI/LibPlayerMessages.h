// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "LibPlayerMessages.generated.h"

class UTextBlock;
class APlayerController;

UENUM(BlueprintType)
enum class ELibPlayerMessageType : uint8
{
	Info,
	Error,
	Clue
};

UCLASS()
class LIBRARYSIMULATOR_API ULibPlayerMessageWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetMessage(const FText& Text, ELibPlayerMessageType Type);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;
	FText PendingText;
	ELibPlayerMessageType PendingType = ELibPlayerMessageType::Info;
};

UCLASS()
class LIBRARYSIMULATOR_API ULibPlayerMessagesSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()
public:
	void Enqueue(const FText& Text, ELibPlayerMessageType Type, float Duration);
	virtual void Deinitialize() override;
private:
	struct FMessage
	{
		FText Text;
		ELibPlayerMessageType Type;
		float Duration;
	};
	TArray<FMessage> Queue;
	UPROPERTY(Transient)
	TObjectPtr<ULibPlayerMessageWidget> ActiveWidget;
	FTimerHandle MessageTimer;
	TWeakObjectPtr<UWorld> TimerWorld;
	void ShowNext();
	void FinishMessage();
};

UCLASS()
class LIBRARYSIMULATOR_API ULibPlayerMessages : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Displays a message for this local player's screen. */
	UFUNCTION(BlueprintCallable, Category="UI|Messages")
	static void ShowPlayerMessage(APlayerController* Player, FText Text,
		ELibPlayerMessageType Type = ELibPlayerMessageType::Info, float Duration = 3.0f);
};
