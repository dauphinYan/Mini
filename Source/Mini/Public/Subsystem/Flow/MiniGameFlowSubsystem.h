#pragma once

#include "Data/Flow/MiniFlowTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"
#include "MiniGameFlowSubsystem.generated.h"

class APlayerController;
class UMiniFlowConfig;
class UMiniQuestSubsystem;
class UMiniTimeSubsystem;

UCLASS()
class MINI_API UMiniGameFlowSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 限定游戏世界
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// 加载配置
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 清理流程
	virtual void Deinitialize() override;

public:
	// 执行带耗任务
	bool RequestExecuteQuest(const FGameplayTag& QuestTag);

	// 休息至下时段
	bool RequestRestToNextPeriod();

	// 推进小时
	bool RequestAdvanceHours(int32 DeltaHours);

	// 触发祭典结局
	bool RequestTriggerFestivalEnding();

	// 重开游戏
	bool RequestResetGame(bool bUseFadeTransition = true);

	// 调试刷新
	bool DebugRefreshWorld();

	// 调试结局
	bool DebugTriggerEnding(bool bUseFadeTransition = false);

	// 添加输入锁
	void AddInputLock(EMiniInputLockReason Reason);

	// 移除输入锁
	void RemoveInputLock(EMiniInputLockReason Reason);

public:
	// 查询输入锁
	bool IsGameplayInputLocked() const { return InputLockMask != 0; }

	// 查询流程占用
	bool IsBusy() const { return CurrentState != EMiniFlowState::FreePlay; }

	// 查询流程状态
	EMiniFlowState GetCurrentState() const { return CurrentState; }

	// 查询结局
	bool GetLastEndingResult(FMiniEndingResult& OutResult) const;

	// 配置是否有效
	bool HasValidConfig() const { return FlowConfig != nullptr; }

public:
	FOnMiniFlowStateChanged OnFlowStateChanged;

	FOnMiniTransitionPhaseChanged OnTransitionPhaseChanged;

	FOnMiniEndingPresented OnEndingPresented;

	FOnMiniEndingClosed OnEndingClosed;

	FOnMiniFlowResetRequested OnFlowResetRequested;

private:
	bool CanBeginRequest(EMiniFlowRequestType RequestType) const;

	bool ValidateRequest(const FMiniPendingFlowRequest& Request) const;

	bool BeginFlowRequest(const FMiniPendingFlowRequest& Request);

	void HandleFadeOutFinished();

	bool ExecuteBlackWindowSettlement();

	void HandleBlackHoldFinished();

	void HandleFadeInFinished();

	bool ResetGame(UMiniTimeSubsystem& Time, UMiniQuestSubsystem& Quest);

	void ApplyInputLockToController();

	void SetFlowState(EMiniFlowState NewState);

	void ClearTransitionTimer();

private:
	UPROPERTY(Transient)
	TObjectPtr<const UMiniFlowConfig> FlowConfig;

	EMiniFlowState CurrentState = EMiniFlowState::FreePlay;

	FMiniPendingFlowRequest PendingRequest;

	FMiniEndingResult LastEndingResult;

	bool bHasEndingResult = false;

	uint8 InputLockMask = 0;

	// 锁定的控制器
	TWeakObjectPtr<APlayerController> LockedController;

	FTimerHandle TransitionTimerHandle;
};
