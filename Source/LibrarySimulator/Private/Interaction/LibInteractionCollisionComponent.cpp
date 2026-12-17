// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.


#include "Interaction/LibInteractionCollisionComponent.h"


namespace
{
    void ConfigureInteractionTrace(UPrimitiveComponent* Component)
    {
        Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Component->SetCollisionObjectType(ECC_WorldDynamic);
        Component->SetCollisionResponseToAllChannels(ECR_Ignore);

        // InteractionTrace must map to ECC_GameTraceChannel1.
        Component->SetCollisionResponseToChannel(
            ECC_GameTraceChannel1,
            ECR_Block
        );

        Component->SetGenerateOverlapEvents(false);
    }
}

ULibInteractionBoxComponent::ULibInteractionBoxComponent()
{
}

void ULibInteractionBoxComponent::BeginPlay()
{
    Super::BeginPlay();
}

void ULibInteractionBoxComponent::OnRegister()
{
    Super::OnRegister();
    
    SetBoxExtent(FVector(50.0f));
    ConfigureInteractionTrace(this);
}

ULibInteractionSphereComponent::ULibInteractionSphereComponent()
{
}

void ULibInteractionSphereComponent::BeginPlay()
{
    Super::BeginPlay();
}

void ULibInteractionSphereComponent::OnRegister()
{
    Super::OnRegister();
    
    SetSphereRadius(50.0f);
    ConfigureInteractionTrace(this);
}
