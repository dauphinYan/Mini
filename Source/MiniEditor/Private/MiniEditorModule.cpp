#include "MiniEditorModule.h"

#include "Debug/SMiniGlobalDebugPanel.h"
#include "Framework/Docking/TabManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SNullWidget.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

#define LOCTEXT_NAMESPACE "MiniEditorModule"

const FName FMiniEditorModule::GlobalDebugTabName(TEXT("MiniGlobalDebugEditor"));

void FMiniEditorModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(GlobalDebugTabName,
		FOnSpawnTab::CreateRaw(this, &FMiniEditorModule::SpawnGlobalDebugTab))
		.SetDisplayName(LOCTEXT("TabTitle", "Global Debug Editor"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug"))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetDeveloperToolsDebugCategory())
		.SetMenuType(ETabSpawnerMenuType::Hidden);
	FTabManager::RegisterDefaultTabWindowSize(FTabId(GlobalDebugTabName), FVector2D(440.0, 760.0));

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FMiniEditorModule::RegisterMenus));
}

void FMiniEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	const TSharedRef<FGlobalTabmanager> TabManager = FGlobalTabmanager::Get();
	if (const TSharedPtr<SDockTab> Tab = TabManager->FindExistingLiveTab(GlobalDebugTabName))
	{
		Tab->RequestCloseTab();
		Tab->SetContent(SNullWidget::NullWidget);
	}
	TabManager->UnregisterNomadTabSpawner(GlobalDebugTabName);
	FTabManager::UnregisterDefaultTabWindowSize(FTabId(GlobalDebugTabName));
}

void FMiniEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped Owner(this);
	const FUIAction OpenTab(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(GlobalDebugTabName); }));
	const FText Label = LOCTEXT("TabTitle", "Global Debug Editor");
	const FText Tooltip = LOCTEXT("OpenTooltip", "打开全局 Debug 编辑器");
	const FSlateIcon Icon(FAppStyle::GetAppStyleSetName(), "Debug");

	UToolMenu* Tools = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	Tools->FindOrAddSection("Mini").AddSubMenu("MiniDebug", LOCTEXT("Mini", "Mini"), FText::GetEmpty(),
		FNewToolMenuDelegate::CreateLambda([OpenTab, Label, Tooltip, Icon](UToolMenu* Menu)
		{
			Menu->AddSection("MiniDebug").AddMenuEntry(GlobalDebugTabName, Label, Tooltip, Icon, OpenTab);
		}));

	UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	Toolbar->FindOrAddSection("Mini").AddEntry(FToolMenuEntry::InitToolBarButton(
		GlobalDebugTabName, OpenTab, Label, Tooltip, Icon));
}

TSharedRef<SDockTab> FMiniEditorModule::SpawnGlobalDebugTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SMiniGlobalDebugPanel)
		];
}

IMPLEMENT_MODULE(FMiniEditorModule, MiniEditor)

#undef LOCTEXT_NAMESPACE
