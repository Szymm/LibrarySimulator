// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Interaction/InteractionPresentationDataAsset.h"

FInteractionPresentation
UInteractionPresentationDataAsset::GetPresentation(
    ELibraryInteractionType InteractionType) const
{
    if (const FInteractionPresentation* Found =
        Presentations.Find(InteractionType))
    {
        return *Found;
    }

    return FInteractionPresentation();
}