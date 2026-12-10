#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Data/Quest/MiniQuestConfig.h"
#include "Data/Quest/MiniQuestSettings.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"

DEFINE_LOG_CATEGORY(LogMiniQuest);

namespace
{
	constexpr int32 QuestSlotHoursPerDay = 24;

	void ReportUnknownQuest(const FGameplayTag& QuestTag)
	{
		UE_LOG(LogMiniQuest, Error, TEXT("Unknown quest tag: %s."), *QuestTag.ToString());
		ensureMsgf(false, TEXT("Define quest %s in Mini Quest Settings."), *QuestTag.ToString());
	}
}

void UMiniQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UMiniTimeSubsystem* Time = Collection.InitializeDependency<UMiniTimeSubsystem>();
	TimeSubsystem = Time;

	const TSoftObjectPtr<UMiniQuestConfig>& ConfigAsset = GetDefault<UMiniQuestSettings>()->QuestConfig;
	QuestConfig = ConfigAsset.LoadSynchronous();
	if (!HasValidConfig())
	{
		UE_LOG(LogMiniQuest, Error, TEXT("Failed to load a valid quest config: %s"), *ConfigAsset.ToString());
		ensureAlwaysMsgf(false, TEXT("Bind and validate the Quest Config in Mini Quest Settings."));
		QuestConfig = nullptr;
		return;
	}

	ResetQuests();
	TimeChangedHandle = Time->OnTimeChanged.AddUObject(this, &UMiniQuestSubsystem::HandleTimeChanged);
}

void UMiniQuestSubsystem::Deinitialize()
{
	if (UMiniTimeSubsystem* Time = TimeSubsystem.Get())
	{
		Time->OnTimeChanged.Remove(TimeChangedHandle);
	}

	TimeChangedHandle.Reset();
	OnQuestStateChanged.Clear();
	QuestStates.Reset();
	QuestConfig = nullptr;
	TimeSubsystem.Reset();

	Super::Deinitialize();
}

bool UMiniQuestSubsystem::AcceptQuest(const FGameplayTag& QuestTag)
{
	return EnsureConfigValid(TEXT("AcceptQuest")) && CanAcceptQuest(QuestTag)
		&& ApplyQuestState(QuestTag, EMiniQuestState::Accepted, EMiniQuestChangeReason::Accept, false);
}

bool UMiniQuestSubsystem::CompleteQuest(const FGameplayTag& QuestTag)
{
	return EnsureConfigValid(TEXT("CompleteQuest")) && CanCompleteQuest(QuestTag)
		&& ApplyQuestState(QuestTag, EMiniQuestState::Completed, EMiniQuestChangeReason::Complete, false);
}

bool UMiniQuestSubsystem::SetQuestStateDebug(const FGameplayTag& QuestTag, EMiniQuestState TargetState)
{
	return EnsureConfigValid(TEXT("SetQuestStateDebug"))
		&& ApplyQuestState(QuestTag, TargetState, EMiniQuestChangeReason::DebugOverride, true);
}

bool UMiniQuestSubsystem::ResetQuests()
{
	if (!EnsureConfigValid(TEXT("ResetQuests")))
	{
		return false;
	}

	QuestStates.Reset();
	for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
	{
		QuestStates.Add(Quest.QuestTag, EMiniQuestState::NotAccepted);
	}

	FMiniQuestStateChangeEvent Event;
	Event.Reason = EMiniQuestChangeReason::Reset;
	Event.bBulkReset = true;
	OnQuestStateChanged.Broadcast(Event);
	return true;
}

EMiniQuestState UMiniQuestSubsystem::GetQuestState(const FGameplayTag& QuestTag) const
{
	if (const EMiniQuestState* State = QuestStates.Find(QuestTag))
	{
		return *State;
	}

	if (EnsureConfigValid(TEXT("GetQuestState")))
	{
		ReportUnknownQuest(QuestTag);
	}

	return EMiniQuestState::NotAccepted;
}

const FMiniQuestDefinition* UMiniQuestSubsystem::GetQuestDefinition(const FGameplayTag& QuestTag) const
{
	if (!EnsureConfigValid(TEXT("GetQuestDefinition")))
	{
		return nullptr;
	}

	const FMiniQuestDefinition* Quest = QuestConfig->FindQuestDefinition(QuestTag);
	if (!Quest)
	{
		ReportUnknownQuest(QuestTag);
	}

	return Quest;
}

bool UMiniQuestSubsystem::CanAcceptQuest(const FGameplayTag& QuestTag) const
{
	const FMiniQuestDefinition* Quest = GetQuestDefinition(QuestTag);
	return Quest && QuestStates.FindChecked(QuestTag) == EMiniQuestState::NotAccepted && IsQuestInValidWindow(QuestTag);
}

bool UMiniQuestSubsystem::CanCompleteQuest(const FGameplayTag& QuestTag) const
{
	const FMiniQuestDefinition* Quest = GetQuestDefinition(QuestTag);
	bool bPassed;
	return Quest && QuestStates.FindChecked(QuestTag) == EMiniQuestState::Accepted
		&& TryIsQuestWindowPassed(*Quest, bPassed) && !bPassed;
}

bool UMiniQuestSubsystem::IsQuestInValidWindow(const FGameplayTag& QuestTag) const
{
	const FMiniQuestDefinition* Quest = GetQuestDefinition(QuestTag);
	const UMiniTimeSubsystem* Time = TimeSubsystem.Get();
	if (!Quest || !Time || !Time->GetCurrentPeriodTag().IsValid())
	{
		return false;
	}

	const FMiniTimeSnapshot Now = Time->GetCurrentTimeSnapshot();
	return Quest->ValidTimeSlots.ContainsByPredicate([&Now](const FMiniQuestTimeSlot& Slot)
	{
		return Slot.Day == Now.Day && Slot.PeriodTag == Now.PeriodTag;
	});
}

bool UMiniQuestSubsystem::IsQuestWindowPassed(const FGameplayTag& QuestTag) const
{
	const FMiniQuestDefinition* Quest = GetQuestDefinition(QuestTag);
	bool bPassed;
	return Quest && TryIsQuestWindowPassed(*Quest, bPassed) && bPassed;
}

bool UMiniQuestSubsystem::HasCausalFlag(const FGameplayTag& CausalTag) const
{
	if (!EnsureConfigValid(TEXT("HasCausalFlag")))
	{
		return false;
	}

	const FMiniQuestDefinition* Quest = QuestConfig->FindQuestByCausalTag(CausalTag);
	return Quest && QuestStates.FindChecked(Quest->QuestTag) == EMiniQuestState::Completed;
}

FGameplayTagContainer UMiniQuestSubsystem::GetActiveCausalTags() const
{
	FGameplayTagContainer CausalTags;
	if (EnsureConfigValid(TEXT("GetActiveCausalTags")))
	{
		for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
		{
			if (Quest.GrantedCausalTag.IsValid() && QuestStates.FindChecked(Quest.QuestTag) == EMiniQuestState::Completed)
			{
				CausalTags.AddTag(Quest.GrantedCausalTag);
			}
		}
	}

	return CausalTags;
}

int32 UMiniQuestSubsystem::GetCompletedKeyQuestCount() const
{
	int32 Count = 0;
	if (EnsureConfigValid(TEXT("GetCompletedKeyQuestCount")))
	{
		for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
		{
			if (Quest.Category == EMiniQuestCategory::KeyPreparation
				&& QuestStates.FindChecked(Quest.QuestTag) == EMiniQuestState::Completed)
			{
				++Count;
			}
		}
	}

	return Count;
}

int32 UMiniQuestSubsystem::GetTotalKeyQuestCount() const
{
	int32 Count = 0;
	if (EnsureConfigValid(TEXT("GetTotalKeyQuestCount")))
	{
		for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
		{
			if (Quest.Category == EMiniQuestCategory::KeyPreparation)
			{
				++Count;
			}
		}
	}

	return Count;
}

void UMiniQuestSubsystem::GetAcceptableQuestsForNpc(const FGameplayTag& NpcTag, TArray<FGameplayTag>& OutQuestTags) const
{
	OutQuestTags.Reset();
	if (!EnsureConfigValid(TEXT("GetAcceptableQuestsForNpc")))
	{
		return;
	}

	TArray<const FMiniQuestDefinition*> Definitions;
	QuestConfig->GetQuestsByAcceptNpc(NpcTag, Definitions);
	for (const FMiniQuestDefinition* Quest : Definitions)
	{
		if (CanAcceptQuest(Quest->QuestTag))
		{
			OutQuestTags.Add(Quest->QuestTag);
		}
	}
}

FGameplayTag UMiniQuestSubsystem::FindQuestForExecutionObject(const FGameplayTag& ObjectTag) const
{
	if (!EnsureConfigValid(TEXT("FindQuestForExecutionObject")))
	{
		return {};
	}

	const FMiniQuestDefinition* Quest = QuestConfig->FindQuestByExecutionObject(ObjectTag);
	return Quest ? Quest->QuestTag : FGameplayTag();
}

void UMiniQuestSubsystem::GetAllQuestTags(TArray<FGameplayTag>& OutQuestTags) const
{
	OutQuestTags.Reset();
	if (!EnsureConfigValid(TEXT("GetAllQuestTags")))
	{
		return;
	}

	OutQuestTags.Reserve(QuestConfig->Quests.Num());
	for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
	{
		OutQuestTags.Add(Quest.QuestTag);
	}
}

bool UMiniQuestSubsystem::HasValidConfig() const
{
	return QuestConfig && QuestConfig->HasValidDefinitions();
}

void UMiniQuestSubsystem::HandleTimeChanged(const FMiniTimeChangeEvent& TimeEvent)
{
	const bool bTimeAdvanced = TimeEvent.Reason == EMiniTimeChangeReason::Advance || TimeEvent.Reason == EMiniTimeChangeReason::Rest;
	if (bTimeAdvanced && (TimeEvent.bDayChanged || TimeEvent.bPeriodChanged))
	{
		EvaluateExpiredQuests();
	}
}

void UMiniQuestSubsystem::EvaluateExpiredQuests()
{
	for (const FMiniQuestDefinition& Quest : QuestConfig->Quests)
	{
		const EMiniQuestState State = QuestStates.FindChecked(Quest.QuestTag);
		bool bPassed;
		if ((State == EMiniQuestState::NotAccepted || State == EMiniQuestState::Accepted)
			&& TryIsQuestWindowPassed(Quest, bPassed) && bPassed)
		{
			ApplyQuestState(Quest.QuestTag, EMiniQuestState::Expired, EMiniQuestChangeReason::Expire, false);
		}
	}
}

bool UMiniQuestSubsystem::ApplyQuestState(const FGameplayTag& QuestTag, EMiniQuestState NewState,
	EMiniQuestChangeReason Reason, bool bForceBroadcast)
{
	EMiniQuestState* State = QuestStates.Find(QuestTag);
	if (!State)
	{
		ReportUnknownQuest(QuestTag);
		return false;
	}

	const EMiniQuestState PreviousState = *State;
	*State = NewState;
	if (PreviousState != NewState || bForceBroadcast)
	{
		OnQuestStateChanged.Broadcast({QuestTag, PreviousState, NewState, Reason, false});
	}

	return true;
}

bool UMiniQuestSubsystem::TryIsQuestWindowPassed(const FMiniQuestDefinition& Quest, bool& bOutPassed) const
{
	const UMiniTimeSubsystem* Time = TimeSubsystem.Get();
	if (!Time || !Time->GetCurrentPeriodTag().IsValid())
	{
		return false;
	}

	const FMiniTimeSnapshot Now = Time->GetCurrentTimeSnapshot();
	int32 CurrentSortKey;
	if (!TryGetSlotSortKey(Now.Day, Now.PeriodTag, CurrentSortKey))
	{
		return false;
	}

	int32 LastSortKey = INDEX_NONE;
	for (const FMiniQuestTimeSlot& Slot : Quest.ValidTimeSlots)
	{
		int32 SlotSortKey;
		if (!TryGetSlotSortKey(Slot.Day, Slot.PeriodTag, SlotSortKey))
		{
			return false;
		}

		LastSortKey = FMath::Max(LastSortKey, SlotSortKey);
	}

	bOutPassed = CurrentSortKey > LastSortKey;
	return true;
}

bool UMiniQuestSubsystem::TryGetSlotSortKey(int32 Day, const FGameplayTag& PeriodTag, int32& OutSortKey) const
{
	int32 StartHour;
	const int64 DaySortKey = int64(Day) * QuestSlotHoursPerDay;
	if (Day < 1 || !TimeSubsystem->GetPeriodStartHour(PeriodTag, StartHour) || DaySortKey + StartHour > MAX_int32)
	{
		UE_LOG(LogMiniQuest, Error, TEXT("Invalid quest time slot: day %d, period %s."), Day, *PeriodTag.ToString());
		ensureMsgf(false, TEXT("Configure an existing schedule period and valid day for quest time slots."));
		return false;
	}

	OutSortKey = int32(DaySortKey + StartHour);
	return true;
}

bool UMiniQuestSubsystem::EnsureConfigValid(const TCHAR* ContextName) const
{
	if (HasValidConfig())
	{
		return true;
	}

	UE_LOG(LogMiniQuest, Error, TEXT("%s: quest config is missing or invalid (%s)."),
		ContextName, *GetNameSafe(QuestConfig.Get()));
	ensureMsgf(false, TEXT("Bind and validate the Quest Config in Mini Quest Settings."));
	return false;
}
