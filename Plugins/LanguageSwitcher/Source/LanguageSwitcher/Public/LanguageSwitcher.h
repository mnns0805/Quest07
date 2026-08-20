#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FLanguageSwitcherModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	TSharedRef<class FExtender> OnExtendBlueprintEditorToolbar(const TSharedRef<class FUICommandList> CommandList, const TArray<UObject*> ContextSensitiveObjects);

private:
	TSharedPtr<class FUICommandList> PluginCommands;
	FDelegateHandle BlueprintMenuExtenderHandle;
};