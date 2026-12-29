// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "UI/LibPlayerMessages.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Player/LibPlayerController.h"
#include "TimerManager.h"

void ULibPlayerMessageWidget::SetMessage(const FText& Text, ELibPlayerMessageType Type)
{
	PendingText = Text;
	PendingType = Type;
	if (MessageText)
	{
		MessageText->SetText(Text);
		const FLinearColor Color = Type == ELibPlayerMessageType::Error
			? FLinearColor(1.f, 0.12f, 0.12f)
			: Type == ELibPlayerMessageType::Clue
				? FLinearColor(1.f, 0.8f, 0.05f) : FLinearColor::White;
		MessageText->SetColorAndOpacity(FSlateColor(Color));
	}
}

TSharedRef<SWidget> ULibPlayerMessageWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Canvas;
		MessageText = WidgetTree->ConstructWidget<UTextBlock>();
		MessageText->SetJustification(ETextJustify::Center);
		MessageText->SetShadowOffset(FVector2D(1.f, 2.f));
		MessageText->SetShadowColorAndOpacity(FLinearColor::Black);
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(MessageText);
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.2f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
		CanvasSlot->SetAutoSize(true);
		SetMessage(PendingText, PendingType);
	}
	return Super::RebuildWidget();
}

void ULibPlayerMessagesSubsystem::Enqueue(const FText& Text,
	ELibPlayerMessageType Type, float Duration)
{
	if (Text.IsEmpty()) return;
	Queue.Add({Text, Type, FMath::Max(Duration, 0.1f)});
	if (!ActiveWidget) ShowNext();
}

void ULibPlayerMessagesSubsystem::ShowNext()
{
	if (Queue.IsEmpty()) return;
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer && GetWorld()
		? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
	if (!PC) { Queue.Reset(); return; }
	const FMessage Message = Queue[0];
	Queue.RemoveAt(0);
	ActiveWidget = CreateWidget<ULibPlayerMessageWidget>(PC);
	if (!ActiveWidget) { Queue.Reset(); return; }
	ActiveWidget->SetMessage(Message.Text, Message.Type);
	ActiveWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	ActiveWidget->AddToPlayerScreen(200);
	TimerWorld = GetWorld();
	GetWorld()->GetTimerManager().SetTimer(MessageTimer, this,
		&ThisClass::FinishMessage, Message.Duration, false);
}

void ULibPlayerMessagesSubsystem::FinishMessage()
{
	if (ActiveWidget) ActiveWidget->RemoveFromParent();
	ActiveWidget = nullptr;
	ShowNext();
}

void ULibPlayerMessagesSubsystem::Deinitialize()
{
	if (TimerWorld.IsValid()) TimerWorld->GetTimerManager().ClearTimer(MessageTimer);
	if (ActiveWidget) ActiveWidget->RemoveFromParent();
	ActiveWidget = nullptr;
	Queue.Reset();
	Super::Deinitialize();
}

void ULibPlayerMessages::ShowPlayerMessage(APlayerController* Player, FText Text,
	ELibPlayerMessageType Type, float Duration)
{
	if (!IsValid(Player) || Text.IsEmpty()) return;
	if (!Player->IsLocalController())
	{
		if (Player->HasAuthority())
			if (ALibPlayerController* LibController = Cast<ALibPlayerController>(Player))
				LibController->ClientShowPlayerMessage(Text, Type, Duration);
		return;
	}
	ULocalPlayer* LocalPlayer = IsValid(Player) && Player->IsLocalController()
		? Player->GetLocalPlayer() : nullptr;
	if (LocalPlayer)
	{
		if (auto* Messages = LocalPlayer->GetSubsystem<ULibPlayerMessagesSubsystem>())
			Messages->Enqueue(Text, Type, Duration);
	}
}
