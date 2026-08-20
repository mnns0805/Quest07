// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/Commands/Commands.h"
#include "MultiSettingsStyle.h"

class FMultiSettingsCommands : public TCommands<FMultiSettingsCommands>
{
public:

	FMultiSettingsCommands()
		: TCommands<FMultiSettingsCommands>(TEXT("MultiSettings"), NSLOCTEXT("Contexts", "MultiSettings", "MultiSettings Plugin"), NAME_None, FMultiSettingsStyle::GetStyleSetName())
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr< FUICommandInfo > PluginAction;
};
