#pragma once

#include "Blueprint/UserWidget.h"
#include "Data/Flow/MiniFlowTypes.h"
#include "Gameplay/MiniHudTypes.h"
#include "TimerManager.h"
#include "MiniFlowWidget.generated.h"

struct FMiniActiveDialogueView;
class UButton;
class UImage;
class UMiniDialogueWidget;
class UTextBlock;

UCLASS()
class MINI_API UMiniFlowWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

public:
	/** 更新时刻 */
	void SetClockText(const FText& Text);

	/** 更新结构化日程 */
	void SetHudTimeView(const FMiniHudTimeView& View);

	/** 更新待办条目 */
	void SetHudQuestView(const FMiniHudQuestView& View);

	/** 显示任务提示 */
	void ShowQuestToast(const FMiniHudQuestToast& Toast, float DurationSeconds = 2.5f);

	/** 收起任务提示 */
	void HideQuestToast();

	/** 播放遮罩阶段 */
	bool HandleTransitionPhase(const FMiniTransitionPhaseEvent& Event);

	/** 更新交互提示 */
	void SetInteractionPrompt(const FText& Text);

	/** 显示结局 */
	void ShowEnding(const FMiniEndingResult& Result);

	/** 关闭结局 */
	void HideEnding();

	/** 显隐日程 */
	void SetClockVisible(bool bVisible);

	/** 显示当前对白 */
	void ShowDialogue(const FMiniActiveDialogueView& View);

	/** 收起当前对白 */
	void HideDialogue();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ClockText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EndingPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingTitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingDescriptionText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingCountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UMiniDialogueWidget> DialogueWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HudPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PeriodText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WeatherText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuestTrackerPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestTrackerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuestToastPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestToastText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PromptContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> FadeOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EndingHintText;

	/** 日程刷新 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnHudTimeUpdated(const FMiniHudTimeView& View);

	/** 待办刷新 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnHudQuestUpdated(const FMiniHudQuestView& View);

	/** 任务提示显示 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnQuestToastShown(const FMiniHudQuestToast& Toast);

	/** 任务提示收起 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnQuestToastHidden();

	/** 交互提示显隐 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnPromptVisibilityChanged(bool bHasPrompt);

	/** 结局展示 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnEndingPresented(const FMiniEndingResult& Result);

	/** 结局收起 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void BP_OnEndingHidden();

private:
	UFUNCTION()
	void RequestRestart();

	void HandleDialogueOptionClicked(int32 OptionIndex);

	FTimerHandle QuestToastTimer;

	float FadeStartTime = 0.0f;

	float FadeDuration = 0.0f;

	bool bFadeToBlack = false;

	bool bPromptVisible = false;

	bool bClockVisible = true;
};
