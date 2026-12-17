// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "Interaction/InteractionTypes.h"
#include "InteractionPresentationDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FInteractionPresentation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor AvailableColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor UnavailableColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector2D CrosshairSize = FVector2D(40.0f, 40.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	bool bPromptsVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (EditCondition = "bPromptsVisible"))
	FText ActionPrompt;
};


UCLASS(BlueprintType)
class LIBRARYSIMULATOR_API UInteractionPresentationDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Interaction|Presentation")
	FInteractionPresentation GetPresentation(
		ELibraryInteractionType InteractionType
	) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Presentation")
	TMap<ELibraryInteractionType, FInteractionPresentation> Presentations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Fonts")
	FSlateFontInfo ActionFont;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Fonts")
	FSlateFontInfo ObjectFont;
};