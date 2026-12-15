// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Input/PlayerInputDataAsset.h"

UInputMappingContext* UPlayerInputDataAsset::GetMappingContext(
	EInputMappingContextType Type
) const
{
	const TObjectPtr<UInputMappingContext>* FoundContext =
		MappingContexts.Find(Type);

	if (!FoundContext)
	{
		return nullptr;
	}

	return FoundContext->Get();
}