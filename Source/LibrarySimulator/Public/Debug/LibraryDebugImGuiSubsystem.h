// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LibraryDebugImGuiSubsystem.generated.h"

/** Development-only ImGui windows for inspecting runtime gameplay state. */
UCLASS()
class LIBRARYSIMULATOR_API ULibraryDebugImGuiSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void DrawDebugUI();
	void DrawInventoryWindow(class APawn* PlayerPawn);
	void DrawInteractionWindow(class APawn* PlayerPawn);

	FDelegateHandle ImGuiDebugDelegateHandle;
	bool bPreviousImGuiInputEnabled = false;
};
