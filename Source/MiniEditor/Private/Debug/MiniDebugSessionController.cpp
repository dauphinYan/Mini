#include "Debug/MiniDebugSessionController.h"

#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Editor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

#define LOCTEXT_NAMESPACE "MiniDebugSession"

DEFINE_LOG_CATEGORY(LogMiniEditor);

FMiniDebugSessionController::~FMiniDebugSessionController()
{
	Shutdown();
}

void FMiniDebugSessionController::InitializeForEditor()
{
	if (PostPIEStartedHandle.IsValid())
	{
		return;
	}

	PostPIEStartedHandle = FEditorDelegates::PostPIEStarted.AddRaw(this, &FMiniDebugSessionController::HandlePIEStarted);
	EndPIEHandle = FEditorDelegates::EndPIE.AddRaw(this, &FMiniDebugSessionController::HandlePIEEnded);
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddRaw(this, &FMiniDebugSessionController::HandleWorldCleanup);
	HandlePIEStarted(false);
}

void FMiniDebugSessionController::Shutdown()
{
	FEditorDelegates::PostPIEStarted.Remove(PostPIEStartedHandle);
	FEditorDelegates::EndPIE.Remove(EndPIEHandle);
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	PostPIEStartedHandle.Reset();
	EndPIEHandle.Reset();
	WorldCleanupHandle.Reset();
	DetachWorld();
}

void FMiniDebugSessionController::HandlePIEStarted(bool bIsSimulating)
{
	if (GEditor && GEditor->PlayWorld)
	{
		BindWorld(GEditor->PlayWorld);
	}
}

void FMiniDebugSessionController::HandlePIEEnded(bool bIsSimulating)
{
	UnbindWorld();
}

void FMiniDebugSessionController::HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	if (BoundWorld.IsValid() && BoundWorld.Get() == World)
	{
		UnbindWorld();
	}
}

bool FMiniDebugSessionController::BindWorld(UWorld* InWorld)
{
	DetachWorld();
	if (!IsValid(InWorld) || !InWorld->IsGameWorld() || InWorld->bIsTearingDown)
	{
		OnStateUpdated.Broadcast();
		return false;
	}

	UGameInstance* GameInstance = InWorld->GetGameInstance();
	UMiniTimeSubsystem* Time = UGameInstance::GetSubsystem<UMiniTimeSubsystem>(GameInstance);
	UMiniQuestSubsystem* Quest = UGameInstance::GetSubsystem<UMiniQuestSubsystem>(GameInstance);
	UMiniGameFlowSubsystem* Flow = InWorld->GetSubsystem<UMiniGameFlowSubsystem>();
	UMiniWorldDirectorSubsystem* Director = InWorld->GetSubsystem<UMiniWorldDirectorSubsystem>();
	if (!Time || !Quest || !Flow || !Director)
	{
		FinishAction(false, LOCTEXT("MissingSubsystem", "游戏会话缺少必需的运行时子系统。"));
		return false;
	}

	BoundWorld = InWorld;
	TimeSubsystem = Time;
	QuestSubsystem = Quest;
	FlowSubsystem = Flow;
	WorldDirectorSubsystem = Director;
	RuntimeState.bIsConnected = true;

	TArray<FGameplayTag> QuestTags;
	Quest->GetAllQuestTags(QuestTags);
	for (const FGameplayTag& Tag : QuestTags)
	{
		const FMiniQuestDefinition& Definition = *Quest->GetQuestDefinition(Tag);
		DraftState.Quests.Add({Tag, Definition.DisplayName, Definition.Category, Definition.GrantedCausalTag});
	}

	TimeChangedHandle = Time->OnTimeChanged.AddLambda([this](const FMiniTimeChangeEvent&) { RefreshRuntimeSnapshot(false); });
	QuestChangedHandle = Quest->OnQuestStateChanged.AddLambda([this](const FMiniQuestStateChangeEvent&) { RefreshRuntimeSnapshot(false); });
	FlowStateChangedHandle = Flow->OnFlowStateChanged.AddLambda([this](EMiniFlowState, EMiniFlowState) { RefreshRuntimeSnapshot(false); });
	EndingPresentedHandle = Flow->OnEndingPresented.AddLambda([this](const FMiniEndingResult&) { RefreshRuntimeSnapshot(false); });
	EndingClosedHandle = Flow->OnEndingClosed.AddLambda([this] { RefreshRuntimeSnapshot(false); });
	Director->OnWorldPresentationRefreshed.AddRaw(this, &FMiniDebugSessionController::HandleWorldRefreshed);
	RefreshRuntimeSnapshot(true);
	return true;
}

void FMiniDebugSessionController::UnbindWorld()
{
	DetachWorld();
	OnStateUpdated.Broadcast();
}

void FMiniDebugSessionController::DetachWorld()
{
	if (UMiniTimeSubsystem* Time = TimeSubsystem.Get())
	{
		Time->OnTimeChanged.Remove(TimeChangedHandle);
	}
	if (UMiniQuestSubsystem* Quest = QuestSubsystem.Get())
	{
		Quest->OnQuestStateChanged.Remove(QuestChangedHandle);
	}
	if (UMiniGameFlowSubsystem* Flow = FlowSubsystem.Get())
	{
		Flow->OnFlowStateChanged.Remove(FlowStateChangedHandle);
		Flow->OnEndingPresented.Remove(EndingPresentedHandle);
		Flow->OnEndingClosed.Remove(EndingClosedHandle);
	}
	if (UMiniWorldDirectorSubsystem* Director = WorldDirectorSubsystem.Get())
	{
		Director->OnWorldPresentationRefreshed.RemoveAll(this);
	}

	BoundWorld.Reset();
	TimeSubsystem.Reset();
	QuestSubsystem.Reset();
	FlowSubsystem.Reset();
	WorldDirectorSubsystem.Reset();
	RuntimeState = {};
	DraftState = {};
	LastActionResult = {};
}

void FMiniDebugSessionController::HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event)
{
	const bool bIsReset = Event.Reason == EMiniWorldRefreshReason::Reset;
	bResetPresentationRefreshed |= bIsReset;
	RefreshRuntimeSnapshot(bIsReset);
}

void FMiniDebugSessionController::SyncDraftFromRuntime()
{
	if (CanApplyAndRefresh() && DraftState.bHasPendingChanges)
	{
		FinishAction(true, LOCTEXT("Synced", "已同步运行时状态。"), true);
	}
}

const UMiniDailyScheduleConfig* FMiniDebugSessionController::GetScheduleConfig() const
{
	const UMiniTimeSubsystem* Time = TimeSubsystem.Get();
	return Time && Time->HasValidConfig() ? Time->GetScheduleConfig() : nullptr;
}

void FMiniDebugSessionController::SetDraftDay(int32 NewDay)
{
	if (CanApplyAndRefresh())
	{
		const UMiniDailyScheduleConfig& Config = *GetScheduleConfig();
		DraftState.Day = FMath::Clamp(NewDay, Config.MinDay, Config.MaxDay);
		UpdateDraftTime();
		OnStateUpdated.Broadcast();
	}
}

void FMiniDebugSessionController::SetDraftPeriod(const FGameplayTag& PeriodTag)
{
	int32 StartHour;
	if (CanApplyAndRefresh() && TimeSubsystem->GetPeriodStartHour(PeriodTag, StartHour))
	{
		SetDraftHour(StartHour);
	}
}

void FMiniDebugSessionController::SetDraftHour(int32 NewHour)
{
	if (CanApplyAndRefresh())
	{
		DraftState.Hour = FMath::Clamp(NewHour, GetScheduleConfig()->PeriodDefinitions[0].StartHour, 23);
		UpdateDraftTime();
		OnStateUpdated.Broadcast();
	}
}

void FMiniDebugSessionController::SetDraftQuestState(const FGameplayTag& QuestTag, EMiniQuestState TargetState)
{
	if (!CanApplyAndRefresh() || TargetState > EMiniQuestState::Completed)
	{
		return;
	}

	if (FMiniDebugQuestItem* Item = DraftState.Quests.FindByPredicate(
		[&QuestTag](const FMiniDebugQuestItem& Quest) { return Quest.QuestTag == QuestTag; }))
	{
		Item->DraftState = TargetState;
		UpdateDirtyFlag();
		OnStateUpdated.Broadcast();
	}
}

void FMiniDebugSessionController::SetAllDraftQuestsState(EMiniQuestState TargetState)
{
	if (!CanApplyAndRefresh() || TargetState > EMiniQuestState::Completed)
	{
		return;
	}

	for (FMiniDebugQuestItem& Item : DraftState.Quests)
	{
		Item.DraftState = TargetState;
	}
	UpdateDirtyFlag();
	OnStateUpdated.Broadcast();
}

void FMiniDebugSessionController::SetKeyDraftQuestsCompleted(int32 TargetCompletedCount)
{
	if (!CanApplyAndRefresh())
	{
		return;
	}

	int32 Remaining = FMath::Clamp(TargetCompletedCount, 0, RuntimeState.TotalKeyQuestCount);
	for (FMiniDebugQuestItem& Item : DraftState.Quests)
	{
		if (Item.Category == EMiniQuestCategory::KeyPreparation)
		{
			Item.DraftState = Remaining-- > 0 ? EMiniQuestState::Completed : EMiniQuestState::NotAccepted;
		}
	}
	UpdateDirtyFlag();
	OnStateUpdated.Broadcast();
}

bool FMiniDebugSessionController::CanApplyAndRefresh(FText* OutReason) const
{
	return CanRunAction(false, OutReason);
}

bool FMiniDebugSessionController::CanTriggerEnding(FText* OutReason) const
{
	return CanRunAction(false, OutReason);
}

bool FMiniDebugSessionController::CanResetGame(FText* OutReason) const
{
	return CanRunAction(true, OutReason);
}

bool FMiniDebugSessionController::CanRunAction(bool bAllowEndingScreen, FText* OutReason) const
{
	FText Reason;
	if (!BoundWorld.IsValid() || !RuntimeState.bIsConnected)
	{
		Reason = LOCTEXT("StartPIE", "请先启动 PIE 游戏会话。");
	}
	else if (!GetScheduleConfig() || !QuestSubsystem.IsValid() || !QuestSubsystem->HasValidConfig()
		|| !FlowSubsystem.IsValid() || !FlowSubsystem->HasValidConfig()
		|| !WorldDirectorSubsystem.IsValid() || !WorldDirectorSubsystem->HasValidConfig())
	{
		Reason = LOCTEXT("InvalidConfig", "运行时配置不完整，请检查项目设置和日志。");
	}
	else if (bIsApplyingDebugBatch)
	{
		Reason = LOCTEXT("BatchInProgress", "正在提交 Debug 操作。");
	}
	else
	{
		const EMiniFlowState State = FlowSubsystem->GetCurrentState();
		if (State == EMiniFlowState::EndingScreen && !bAllowEndingScreen)
		{
			Reason = LOCTEXT("EndingGate", "当前处于结局结算页，请先点击「一键全局重置」。");
		}
		else if (State != EMiniFlowState::FreePlay && State != EMiniFlowState::EndingScreen)
		{
			Reason = LOCTEXT("TransitionGate", "黑屏转场进行中，请等待结束。");
		}
	}

	if (OutReason)
	{
		*OutReason = Reason;
	}
	return Reason.IsEmpty();
}

FMiniDebugActionResult FMiniDebugSessionController::ApplyDraftAndRefreshWorld()
{
	FText Reason;
	if (!CanApplyAndRefresh(&Reason))
	{
		return bIsApplyingDebugBatch ? FMiniDebugActionResult{false, Reason} : FinishAction(false, Reason);
	}
	if (!DraftState.PreviewWeatherTag.IsValid())
	{
		return FinishAction(false, LOCTEXT("WeatherMissing", "目标时段缺少天气配置，草稿未提交。"));
	}

	UMiniTimeSubsystem& Time = *TimeSubsystem.Get();
	UMiniQuestSubsystem& Quest = *QuestSubsystem.Get();
	const FMiniTimeSnapshot PreviousTime = Time.GetCurrentTimeSnapshot();
	const bool bChangeTime = DraftState.Day != PreviousTime.Day || DraftState.Hour != PreviousTime.Hour;
	bool bSuccess;
	{
		TGuardValue<bool> Applying(bIsApplyingDebugBatch, true);
		bSuccess = !bChangeTime || Time.JumpToTime(DraftState.Day, DraftState.Hour);
		TArray<TPair<FGameplayTag, EMiniQuestState>> AppliedQuests;
		for (const FMiniDebugQuestItem& Item : DraftState.Quests)
		{
			if (!bSuccess)
			{
				break;
			}
			const EMiniQuestState Previous = Quest.GetQuestState(Item.QuestTag);
			if (Previous != Item.DraftState)
			{
				bSuccess = Quest.SetQuestStateDebug(Item.QuestTag, Item.DraftState);
				if (bSuccess)
				{
					AppliedQuests.Emplace(Item.QuestTag, Previous);
				}
			}
		}
		bSuccess = bSuccess && FlowSubsystem->DebugRefreshWorld();

		// 刷新会先校验再应用，失败时只需恢复核心状态。
		if (!bSuccess)
		{
			if (bChangeTime)
			{
				Time.JumpToTime(PreviousTime.Day, PreviousTime.Hour);
			}
			for (const auto& Entry : AppliedQuests)
			{
				Quest.SetQuestStateDebug(Entry.Key, Entry.Value);
			}
			UE_LOG(LogMiniEditor, Warning, TEXT("Debug refresh failed for Day %d at %02d:00."), DraftState.Day, DraftState.Hour);
		}
	}

	return FinishAction(bSuccess, bSuccess
		? LOCTEXT("RefreshSuccess", "已应用草稿并刷新世界表现。")
		: LOCTEXT("RefreshFailure", "世界刷新失败，已恢复运行时状态并保留草稿。请查看日志。"), bSuccess);
}

FMiniDebugActionResult FMiniDebugSessionController::TriggerEndingDebug()
{
	FText Reason;
	if (!CanTriggerEnding(&Reason))
	{
		return bIsApplyingDebugBatch ? FMiniDebugActionResult{false, Reason} : FinishAction(false, Reason);
	}

	const bool bHasDraft = DraftState.bHasPendingChanges;
	bool bSuccess;
	FMiniEndingResult Ending;
	{
		TGuardValue<bool> Applying(bIsApplyingDebugBatch, true);
		bSuccess = FlowSubsystem->DebugTriggerEnding(false) && FlowSubsystem->GetLastEndingResult(Ending);
	}
	if (!bSuccess)
	{
		return FinishAction(false, LOCTEXT("EndingFailure", "结局结算失败，请查看日志。"));
	}
	return FinishAction(true, FText::Format(bHasDraft
		? LOCTEXT("EndingSuccessWithDraft", "已按运行时状态结算「{0}」。仍有未应用的草稿。")
		: LOCTEXT("EndingSuccess", "已结算「{0}」。"), Ending.Title));
}

FMiniDebugActionResult FMiniDebugSessionController::ResetGameDebug()
{
	FText Reason;
	if (!CanResetGame(&Reason))
	{
		return bIsApplyingDebugBatch ? FMiniDebugActionResult{false, Reason} : FinishAction(false, Reason);
	}

	bool bSuccess;
	{
		TGuardValue<bool> Applying(bIsApplyingDebugBatch, true);
		bResetPresentationRefreshed = false;
		bSuccess = FlowSubsystem->RequestResetGame(false) && bResetPresentationRefreshed;
	}
	return FinishAction(bSuccess, bSuccess
		? LOCTEXT("ResetSuccess", "已重开游戏并同步草稿。")
		: LOCTEXT("ResetFailure", "重开结算失败，请检查出生点和世界刷新日志。"), bSuccess);
}

void FMiniDebugSessionController::RefreshRuntimeSnapshot(bool bSyncDraft)
{
	if (bIsApplyingDebugBatch)
	{
		return;
	}

	if (RuntimeState.bIsConnected)
	{
		const UMiniQuestSubsystem& Quest = *QuestSubsystem.Get();
		RuntimeState.CurrentTime = TimeSubsystem->GetCurrentTimeSnapshot();
		RuntimeState.FlowState = FlowSubsystem->GetCurrentState();
		RuntimeState.TotalKeyQuestCount = Quest.GetTotalKeyQuestCount();
		RuntimeState.CompletedKeyQuestCount = Quest.GetCompletedKeyQuestCount();
		RuntimeState.ActiveCausalTags = Quest.GetActiveCausalTags();
		RuntimeState.LastEndingResult = {};
		RuntimeState.bHasEndingResult = FlowSubsystem->GetLastEndingResult(RuntimeState.LastEndingResult);

		const bool bReplaceDraft = bSyncDraft || !DraftState.bHasPendingChanges;
		for (FMiniDebugQuestItem& Item : DraftState.Quests)
		{
			Item.RuntimeState = Quest.GetQuestState(Item.QuestTag);
			if (bReplaceDraft)
			{
				Item.DraftState = Item.RuntimeState;
			}
		}
		if (bReplaceDraft)
		{
			DraftState.Day = RuntimeState.CurrentTime.Day;
			DraftState.Hour = RuntimeState.CurrentTime.Hour;
		}
		UpdateDraftTime();
	}
	OnStateUpdated.Broadcast();
}

void FMiniDebugSessionController::UpdateDraftTime()
{
	DraftState.PeriodTag = {};
	DraftState.PreviewWeatherTag = {};
	const UMiniDailyScheduleConfig* Config = GetScheduleConfig();
	if (Config && Config->ResolvePeriodByHour(DraftState.Hour, DraftState.PeriodTag))
	{
		DraftState.PreviewWeatherTag = TimeSubsystem->GetWeatherForSlot(DraftState.Day, DraftState.PeriodTag);
	}
	UpdateDirtyFlag();
}

void FMiniDebugSessionController::UpdateDirtyFlag()
{
	DraftState.bHasPendingChanges = DraftState.Day != RuntimeState.CurrentTime.Day
		|| DraftState.Hour != RuntimeState.CurrentTime.Hour
		|| DraftState.Quests.ContainsByPredicate([](const FMiniDebugQuestItem& Item) { return Item.RuntimeState != Item.DraftState; });
}

FMiniDebugActionResult FMiniDebugSessionController::FinishAction(bool bSuccess, const FText& Message, bool bSyncDraft)
{
	LastActionResult = {bSuccess, Message};
	RefreshRuntimeSnapshot(bSyncDraft);
	return LastActionResult;
}

#undef LOCTEXT_NAMESPACE
