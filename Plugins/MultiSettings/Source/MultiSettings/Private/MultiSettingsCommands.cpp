// Copyright Epic Games, Inc. All Rights Reserved.

#include "MultiSettingsCommands.h"

#define LOCTEXT_NAMESPACE "FMultiSettingsModule"

void FMultiSettingsCommands::RegisterCommands()
{
	UI_COMMAND(PluginAction, "MultiSettings", "Execute MultiSettings action", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
