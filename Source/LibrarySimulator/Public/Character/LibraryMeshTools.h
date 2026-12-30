// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LibraryMeshTools.generated.h"

class USkeletalMesh;
class UAnimBlueprint;
class UBlendSpace;

UCLASS()
class LIBRARYSIMULATOR_API ULibraryMeshTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Editor|Animation")
	static bool AddBookAimToAnimBlueprint(UAnimBlueprint* Blueprint);
	UFUNCTION(BlueprintCallable, Category="Editor|Animation")
	static bool ConnectBookAimOffset(UAnimBlueprint* Blueprint, UBlendSpace* AimOffset);
	// Editor utility. Pass a duplicate of the source mesh, never the source asset.
	UFUNCTION(BlueprintCallable, Category="Editor|Mesh")
	static bool KeepArmGeometry(USkeletalMesh* Mesh);
};
