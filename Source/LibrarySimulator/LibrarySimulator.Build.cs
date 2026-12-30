// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LibrarySimulator : ModuleRules
{
	public LibrarySimulator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"DeveloperSettings",
			"GameplayTags",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
		});
		if (Target.bBuildEditor)
		{
            PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "SkeletalMeshDescription", "AnimationCore", "UnrealEd", "AnimGraph", "AnimGraphRuntime", "BlueprintGraph", "Engine" });
		}

		bool bWithLibraryImGuiDebug =
			Target.Configuration != UnrealTargetConfiguration.Shipping
			&& Target.Configuration != UnrealTargetConfiguration.Test;
		PublicDefinitions.Add(
			$"WITH_LIBRARY_IMGUI_DEBUG={(bWithLibraryImGuiDebug ? 1 : 0)}");

		if (bWithLibraryImGuiDebug)
		{
			PrivateDependencyModuleNames.Add("ImGui");
		}
	}
}
