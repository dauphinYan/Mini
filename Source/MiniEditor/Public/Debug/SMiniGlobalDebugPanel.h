#pragma once

#include "Widgets/SCompoundWidget.h"

class FMiniDebugSessionController;
class SHorizontalBox;
class SVerticalBox;
class UWorld;

class SMiniGlobalDebugPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMiniGlobalDebugPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual ~SMiniGlobalDebugPanel() override;

private:
	TSharedRef<SWidget> BuildRuntimeStatusSection();

	TSharedRef<SWidget> BuildTimeControlSection();

	TSharedRef<SWidget> BuildQuestControlSection();

	TSharedRef<SWidget> BuildFlowActionsSection();

	void RebuildDynamicSections();

private:
	TSharedPtr<FMiniDebugSessionController> Controller;

	TSharedPtr<SHorizontalBox> DayButtonBox;

	TSharedPtr<SHorizontalBox> PeriodButtonBox;

	TSharedPtr<SHorizontalBox> QuestPresetsBox;

	TSharedPtr<SVerticalBox> QuestListBox;

	const UWorld* DisplayedWorld = nullptr;
};
