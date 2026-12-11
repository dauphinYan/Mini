#pragma once

#include "Data/Flow/MiniFlowTypes.h"
#include "Data/Quest/MiniQuestTypes.h"
#include "Data/Time/MiniTimeTypes.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMiniEditor, Log, All);

struct FMiniDebugQuestItem
{
	FGameplayTag QuestTag;

	FText DisplayName;

	EMiniQuestCategory Category = EMiniQuestCategory::OptionalDaily;

	FGameplayTag GrantedCausalTag;

	EMiniQuestState RuntimeState = EMiniQuestState::NotAccepted;

	EMiniQuestState DraftState = EMiniQuestState::NotAccepted;
};

struct FMiniDebugDraftState
{
	int32 Day = 1;

	int32 Hour = 6;

	FGameplayTag PeriodTag;

	FGameplayTag PreviewWeatherTag;

	TArray<FMiniDebugQuestItem> Quests;

	bool bHasPendingChanges = false;
};

struct FMiniDebugRuntimeState
{
	bool bIsConnected = false;

	FMiniTimeSnapshot CurrentTime;

	EMiniFlowState FlowState = EMiniFlowState::FreePlay;

	int32 CompletedKeyQuestCount = 0;

	int32 TotalKeyQuestCount = 0;

	FGameplayTagContainer ActiveCausalTags;

	bool bHasEndingResult = false;

	FMiniEndingResult LastEndingResult;
};

struct FMiniDebugActionResult
{
	bool bSuccess = false;

	FText Message;
};
