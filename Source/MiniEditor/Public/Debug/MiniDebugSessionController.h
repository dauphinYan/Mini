#pragma once

#include "Debug/MiniDebugTypes.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UMiniDailyScheduleConfig;
class UMiniGameFlowSubsystem;
class UMiniQuestSubsystem;
class UMiniTimeSubsystem;
class UMiniWorldDirectorSubsystem;
class UWorld;
struct FMiniWorldRefreshEvent;

class FMiniDebugSessionController
{
public:
	FMiniDebugSessionController() = default;

	~FMiniDebugSessionController();

	FMiniDebugSessionController(const FMiniDebugSessionController&) = delete;

	FMiniDebugSessionController& operator=(const FMiniDebugSessionController&) = delete;

	// 追踪编辑器的主 PIE 会话。
	void InitializeForEditor();

	// 解除编辑器与运行时订阅。
	void Shutdown();

	// 绑定游戏世界并采集初始状态。
	bool BindWorld(UWorld* InWorld);

	// 断开当前世界并清除草稿。
	void UnbindWorld();

	// 丢弃草稿并回拉运行态。
	void SyncDraftFromRuntime();

	// 修改草稿日期。
	void SetDraftDay(int32 NewDay);

	// 跳到草稿时段起点。
	void SetDraftPeriod(const FGameplayTag& PeriodTag);

	// 修改小时并推导时段。
	void SetDraftHour(int32 NewHour);

	// 修改单项任务草稿。
	void SetDraftQuestState(const FGameplayTag& QuestTag, EMiniQuestState TargetState);

	// 批量修改任务草稿。
	void SetAllDraftQuestsState(EMiniQuestState TargetState);

	// 按配置顺序预设关键任务。
	void SetKeyDraftQuestsCompleted(int32 TargetCompletedCount);

	// 检查提交门禁。
	bool CanApplyAndRefresh(FText* OutReason = nullptr) const;

	// 检查结局门禁。
	bool CanTriggerEnding(FText* OutReason = nullptr) const;

	// 检查重开门禁。
	bool CanResetGame(FText* OutReason = nullptr) const;

	// 提交草稿并刷新世界。
	FMiniDebugActionResult ApplyDraftAndRefreshWorld();

	// 使用已提交的任务结算。
	FMiniDebugActionResult TriggerEndingDebug();

	// 即时重开并同步草稿。
	FMiniDebugActionResult ResetGameDebug();

public:
	// 获取运行时镜像。
	const FMiniDebugRuntimeState& GetRuntimeState() const { return RuntimeState; }

	// 获取当前草稿。
	const FMiniDebugDraftState& GetDraftState() const { return DraftState; }

	// 获取最近操作反馈。
	const FMiniDebugActionResult& GetLastActionResult() const { return LastActionResult; }

	// 获取当前世界的日程配置。
	const UMiniDailyScheduleConfig* GetScheduleConfig() const;

	// 获取绑定的会话世界。
	const UWorld* GetBoundWorld() const { return BoundWorld.Get(); }

public:
	FSimpleMulticastDelegate OnStateUpdated;

private:
	void HandlePIEStarted(bool bIsSimulating);

	void HandlePIEEnded(bool bIsSimulating);

	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	void DetachWorld();

	void HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event);

	void RefreshRuntimeSnapshot(bool bSyncDraft);

	void UpdateDraftTime();

	void UpdateDirtyFlag();

	bool CanRunAction(bool bAllowEndingScreen, FText* OutReason) const;

	FMiniDebugActionResult FinishAction(bool bSuccess, const FText& Message, bool bSyncDraft = false);

private:
	TWeakObjectPtr<UWorld> BoundWorld;

	TWeakObjectPtr<UMiniTimeSubsystem> TimeSubsystem;

	TWeakObjectPtr<UMiniQuestSubsystem> QuestSubsystem;

	TWeakObjectPtr<UMiniGameFlowSubsystem> FlowSubsystem;

	TWeakObjectPtr<UMiniWorldDirectorSubsystem> WorldDirectorSubsystem;

	FMiniDebugRuntimeState RuntimeState;

	FMiniDebugDraftState DraftState;

	FMiniDebugActionResult LastActionResult;

	// 批量操作结束后统一采集状态。
	bool bIsApplyingDebugBatch = false;

	// 即时重开以世界刷新成功作为结算成功的依据。
	bool bResetPresentationRefreshed = false;

	FDelegateHandle PostPIEStartedHandle;

	FDelegateHandle EndPIEHandle;

	FDelegateHandle WorldCleanupHandle;

	FDelegateHandle TimeChangedHandle;

	FDelegateHandle QuestChangedHandle;

	FDelegateHandle FlowStateChangedHandle;

	FDelegateHandle EndingPresentedHandle;

	FDelegateHandle EndingClosedHandle;
};
