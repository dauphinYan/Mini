#pragma once

#include "Modules/ModuleManager.h"
#include "Templates/SharedPointer.h"
#include "UObject/NameTypes.h"

class FSpawnTabArgs;
class SDockTab;

class FMiniEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;

	virtual void ShutdownModule() override;

	static const FName GlobalDebugTabName;

private:
	void RegisterMenus();

	TSharedRef<SDockTab> SpawnGlobalDebugTab(const FSpawnTabArgs& Args);
};
