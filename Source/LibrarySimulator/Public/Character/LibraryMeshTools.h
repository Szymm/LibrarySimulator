// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LibraryMeshTools.generated.h"

class USkeletalMesh;

UCLASS()
class LIBRARYSIMULATOR_API ULibraryMeshTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	// Editor utility. Pass a duplicate of the source mesh, never the source asset.
	UFUNCTION(BlueprintCallable, Category="Editor|Mesh")
	static bool KeepArmGeometry(USkeletalMesh* Mesh);
};
