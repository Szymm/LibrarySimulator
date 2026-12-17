// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.

#include "Settings/LibraryDeveloperSettings.h"

const ULibraryDeveloperSettings* ULibraryDeveloperSettings::Get()
{
    return GetDefault<ULibraryDeveloperSettings>();
}
