// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "LibInteractionCollisionComponent.generated.h"


UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API ULibInteractionBoxComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	ULibInteractionBoxComponent();
	
	virtual void BeginPlay() override;
	virtual void OnRegister() override;
};

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class LIBRARYSIMULATOR_API ULibInteractionSphereComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	ULibInteractionSphereComponent();
	
	virtual void BeginPlay() override;
	virtual void OnRegister() override;
};