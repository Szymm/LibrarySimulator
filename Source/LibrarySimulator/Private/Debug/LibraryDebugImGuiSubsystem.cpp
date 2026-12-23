// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Debug/LibraryDebugImGuiSubsystem.h"

#if WITH_LIBRARY_IMGUI_DEBUG

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ImGuiDelegates.h"
#include "ImGuiModule.h"
#include "ImGuiModuleProperties.h"
#include "Engine/DataTable.h"
#include "Interaction/CarryComponent.h"
#include "Interaction/InteractionComponent.h"
#include "Interaction/PickableItemBase.h"
#include "Inventory/InventoryTypes.h"
#include "Inventory/LibInventoryComponent.h"
#include "Inventory/LibInventoryContainer.h"
#include "Inventory/LibInventoryItemDefinition.h"
#include "Inventory/LibInventoryItemInstance.h"
#include "Inventory/InventoryItemVariantData.h"
#include "HAL/IConsoleManager.h"
#include "imgui.h"

namespace
{
	TAutoConsoleVariable<int32> CVarLibraryDebugVisible(
		TEXT("lib.Debug.Visible"),
		0,
		TEXT("Show the Library Simulator ImGui Debug window."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarLibraryDebugInventory(
		TEXT("lib.Debug.Inventory"),
		0,
		TEXT("Show the inventory ImGui debug window."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarLibraryDebugInteraction(
		TEXT("lib.Debug.Interaction"),
		0,
		TEXT("Show the interaction ImGui debug window."),
		ECVF_Default);

	void SetConsoleVariable(TAutoConsoleVariable<int32>& Variable, bool bEnabled)
	{
		Variable->Set(bEnabled ? 1 : 0, ECVF_SetByConsole);
	}

	FString GetItemDebugName(const ULibInventoryItemInstance* Item)
	{
		if (!IsValid(Item))
		{
			return TEXT("Empty");
		}

		const ULibInventoryItemDefinition* Definition = Item->GetDefinition();
		if (!IsValid(Definition))
		{
			return FString::Printf(TEXT("Invalid definition (%s)"), *Item->GetName());
		}

		FLibInventoryItemVariantData VariantData;
		if (Item->GetVariantData(VariantData)
			&& !VariantData.DisplayName.IsEmpty())
		{
			return FString::Printf(
				TEXT("%s | %s"),
				*VariantData.DisplayName.ToString(),
				*Item->GetVariantId().ToString());
		}

		return FString::Printf(
			TEXT("%s | %s"),
			*GetNameSafe(Definition),
			*Item->GetVariantId().ToString());
	}
}

void ULibraryDebugImGuiSubsystem::Initialize(
	FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (FImGuiModule::IsAvailable())
	{
		bPreviousImGuiInputEnabled =
			FImGuiModule::Get().GetProperties().IsInputEnabled();
	}

	ImGuiDebugDelegateHandle = FImGuiDelegates::OnWorldDebug(GetWorld())
		.AddUObject(this, &ThisClass::DrawDebugUI);
}

void ULibraryDebugImGuiSubsystem::Deinitialize()
{
	if (ImGuiDebugDelegateHandle.IsValid())
	{
		FImGuiDelegates::OnWorldDebug(GetWorld())
			.Remove(ImGuiDebugDelegateHandle);
		ImGuiDebugDelegateHandle.Reset();
	}

	Super::Deinitialize();
}

void ULibraryDebugImGuiSubsystem::DrawDebugUI()
{
	if (!FImGuiModule::IsAvailable())
	{
		return;
	}

	const bool bImGuiInputEnabled =
		FImGuiModule::Get().GetProperties().IsInputEnabled();
	if (bImGuiInputEnabled && !bPreviousImGuiInputEnabled)
	{
		// The shortcut can be pressed while the game viewport has focus. Open
		// the main debug window before ImGui takes focus, but preserve all debug
		// window visibility settings when focus is returned to the game.
		SetConsoleVariable(CVarLibraryDebugVisible, true);
	}
	bPreviousImGuiInputEnabled = bImGuiInputEnabled;

	bool bShowMainWindow = CVarLibraryDebugVisible.GetValueOnGameThread() != 0;
	if (bShowMainWindow)
	{
		ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f), ImGuiCond_Once);
		const bool bMainWindowContentsVisible = ImGui::Begin(
			"Debug",
			&bShowMainWindow,
			ImGuiWindowFlags_AlwaysAutoResize);

		if (bMainWindowContentsVisible)
		{
			bool bShowInventory =
				CVarLibraryDebugInventory.GetValueOnGameThread() != 0;
			if (ImGui::Checkbox("Inventory", &bShowInventory))
			{
				SetConsoleVariable(CVarLibraryDebugInventory, bShowInventory);
			}

			bool bShowInteraction =
				CVarLibraryDebugInteraction.GetValueOnGameThread() != 0;
			if (ImGui::Checkbox("Interaction", &bShowInteraction))
			{
				SetConsoleVariable(CVarLibraryDebugInteraction, bShowInteraction);
			}
		}
		ImGui::End();

		SetConsoleVariable(CVarLibraryDebugVisible, bShowMainWindow);
	}

	APawn* PlayerPawn = GetWorld()->GetFirstPlayerController()
		? GetWorld()->GetFirstPlayerController()->GetPawn()
		: nullptr;

	if (CVarLibraryDebugInventory.GetValueOnGameThread() != 0)
	{
		DrawInventoryWindow(PlayerPawn);
	}

	if (CVarLibraryDebugInteraction.GetValueOnGameThread() != 0)
	{
		DrawInteractionWindow(PlayerPawn);
	}
}

void ULibraryDebugImGuiSubsystem::DrawInventoryWindow(APawn* PlayerPawn)
{
	bool bShowWindow = CVarLibraryDebugInventory.GetValueOnGameThread() != 0;
	ImGui::SetNextWindowPos(ImVec2(380.0f, 40.0f), ImGuiCond_Once);
	const bool bWindowContentsVisible = ImGui::Begin(
		"Inventory",
		&bShowWindow,
		ImGuiWindowFlags_AlwaysAutoResize);
	if (bWindowContentsVisible)
	{
		const ULibInventoryComponent* Inventory = IsValid(PlayerPawn)
			? PlayerPawn->FindComponentByClass<ULibInventoryComponent>()
			: nullptr;

		if (!IsValid(Inventory) || !IsValid(Inventory->GetContainer()))
		{
			ImGui::TextUnformatted("Player inventory is unavailable.");
		}
		else
		{
			for (const FLibInventorySlot& Slot :
				Inventory->GetContainer()->GetSlots())
			{
				const FString SlotName = Slot.Setup.DisplayName.IsEmpty()
					? UEnum::GetValueAsString(Slot.Setup.Slot)
					: Slot.Setup.DisplayName.ToString();
				int32 OccupiedCells = 0;
				for (const TObjectPtr<ULibInventoryItemInstance>& Item : Slot.Cells)
				{
					OccupiedCells += IsValid(Item.Get()) ? 1 : 0;
				}
				const FString SlotHeader = FString::Printf(
					TEXT("%s (%d/%d)"),
					*SlotName,
					OccupiedCells,
					Slot.Setup.CapacityUnits);
				ImGui::SeparatorText(TCHAR_TO_UTF8(*SlotHeader));

				for (int32 CellIndex = 0; CellIndex < Slot.Cells.Num(); ++CellIndex)
				{
					const FString ItemName =
						GetItemDebugName(Slot.Cells[CellIndex].Get());
					ImGui::BulletText(
						"Cell %d: %s",
						CellIndex,
						TCHAR_TO_UTF8(*ItemName));
				}
			}
		}

		const UCarryComponent* Carry = IsValid(PlayerPawn)
			? PlayerPawn->FindComponentByClass<UCarryComponent>()
			: nullptr;
		const APickableItemBase* HeldItem = IsValid(Carry)
			? Cast<APickableItemBase>(Carry->GetHeldItem())
			: nullptr;
		FString HeldItemName = TEXT("None");
		if (IsValid(HeldItem))
		{
			HeldItemName = GetNameSafe(HeldItem);
			const ULibInventoryItemDefinition* Definition =
				HeldItem->GetInventoryItemDefinition();
			if (IsValid(Definition)
				&& IsValid(Definition->VariantDataTable.Get()))
			{
				if (const FLibInventoryItemVariantData* VariantData =
					Definition->VariantDataTable->FindRow<FLibInventoryItemVariantData>(
						HeldItem->GetItemVariantId(),
						TEXT("Library ImGui held item lookup"),
						false))
				{
					if (!VariantData->DisplayName.IsEmpty())
					{
						HeldItemName = FString::Printf(
							TEXT("%s (%s)"),
							*VariantData->DisplayName.ToString(),
							*GetNameSafe(HeldItem));
					}
				}
			}
		}
		ImGui::Separator();
		ImGui::Text("Held item: %s", TCHAR_TO_UTF8(*HeldItemName));
	}
	ImGui::End();

	SetConsoleVariable(CVarLibraryDebugInventory, bShowWindow);
}

void ULibraryDebugImGuiSubsystem::DrawInteractionWindow(APawn* PlayerPawn)
{
	bool bShowWindow = CVarLibraryDebugInteraction.GetValueOnGameThread() != 0;
	ImGui::SetNextWindowPos(ImVec2(380.0f, 360.0f), ImGuiCond_Once);
	const bool bWindowContentsVisible = ImGui::Begin(
		"Interaction",
		&bShowWindow,
		ImGuiWindowFlags_AlwaysAutoResize);
	if (bWindowContentsVisible)
	{
		const UInteractionComponent* Interaction = IsValid(PlayerPawn)
			? PlayerPawn->FindComponentByClass<UInteractionComponent>()
			: nullptr;

		if (!IsValid(Interaction) || !Interaction->HasCurrentOption())
		{
			const FString LookedAtName = IsValid(Interaction)
				? GetNameSafe(Interaction->GetLookedAtTarget())
				: FString(TEXT("Unavailable"));
			ImGui::Text("Looked at: %s", TCHAR_TO_UTF8(*LookedAtName));
			ImGui::TextUnformatted("No current interaction option.");
		}
		else
		{
			const FInteractionOption Option = Interaction->GetCurrentOption();
			const FString LookedAtName =
				GetNameSafe(Interaction->GetLookedAtTarget());
			const FString TypeName = UEnum::GetValueAsString(Option.InteractionType);
			const FString SubjectName = GetNameSafe(Option.Subject);
			const FString Prompt = Option.ObjectPrompt.ToString();
			const FString Feedback = Option.FeedbackMessage.ToString();

			ImGui::Text("Looked at: %s", TCHAR_TO_UTF8(*LookedAtName));
			ImGui::Text("Available: %s", Option.bAvailable ? "Yes" : "No");
			ImGui::Text("Action: %s", TCHAR_TO_UTF8(*TypeName));
			ImGui::Text("Subject: %s", TCHAR_TO_UTF8(*SubjectName));
			ImGui::Text("Prompt: %s", TCHAR_TO_UTF8(*Prompt));
			if (!Option.bAvailable && !Feedback.IsEmpty())
			{
				ImGui::Text("Blocked reason: %s", TCHAR_TO_UTF8(*Feedback));
			}
		}
	}
	ImGui::End();

	SetConsoleVariable(CVarLibraryDebugInteraction, bShowWindow);
}

#else

void ULibraryDebugImGuiSubsystem::Initialize(
	FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void ULibraryDebugImGuiSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void ULibraryDebugImGuiSubsystem::DrawDebugUI() {}
void ULibraryDebugImGuiSubsystem::DrawInventoryWindow(APawn*) {}
void ULibraryDebugImGuiSubsystem::DrawInteractionWindow(APawn*) {}

#endif
