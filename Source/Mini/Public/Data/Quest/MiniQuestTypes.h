#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MiniQuestTypes.generated.h"

MINI_API DECLARE_LOG_CATEGORY_EXTERN(LogMiniQuest, Log, All);

UENUM(BlueprintType)
enum class EMiniQuestState : uint8
{
	NotAccepted,
	Accepted,
	Expired,
	Completed
};

UENUM(BlueprintType)
enum class EMiniQuestCategory : uint8
{
	KeyPreparation,
	OptionalDaily
};

enum class EMiniQuestChangeReason : uint8
{
	Accept,
	Complete,
	Expire,
	DebugOverride,
	Reset
};

USTRUCT()
struct FMiniQuestTimeSlot
{
	GENERATED_BODY()

	/** 可接取的游戏日 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (ClampMin = "1"))
	int32 Day = 1;

	/** 可接取的时段 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (Categories = "Time.Period"))
	FGameplayTag PeriodTag;
};

USTRUCT()
struct FMiniQuestDefinition
{
	GENERATED_BODY()

	/** 唯一任务标识 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (Categories = "Quest"))
	FGameplayTag QuestTag;

	/** 界面显示名称 */
	UPROPERTY(EditAnywhere, Category = "Quest")
	FText DisplayName;

	/** 关键筹备或可选日常 */
	UPROPERTY(EditAnywhere, Category = "Quest")
	EMiniQuestCategory Category = EMiniQuestCategory::OptionalDaily;

	/** 可提供任务的角色 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (Categories = "NPC"))
	FGameplayTagContainer AcceptNpcTags;

	/** 用于执行任务的物件 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (Categories = "Interactable"))
	FGameplayTag ExecutionObjectTag;

	/** 允许接取的日期时段 */
	UPROPERTY(EditAnywhere, Category = "Quest")
	TArray<FMiniQuestTimeSlot> ValidTimeSlots;

	/** 执行消耗的小时数 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (ClampMin = "1"))
	int32 ExecutionCostHours = 1;

	/** 完成时生效的因果标记 */
	UPROPERTY(EditAnywhere, Category = "Quest", meta = (Categories = "Causal"))
	FGameplayTag GrantedCausalTag;
};

struct FMiniQuestStateChangeEvent
{
	FGameplayTag QuestTag;

	EMiniQuestState PreviousState = EMiniQuestState::NotAccepted;

	EMiniQuestState CurrentState = EMiniQuestState::NotAccepted;

	EMiniQuestChangeReason Reason = EMiniQuestChangeReason::Accept;

	bool bBulkReset = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniQuestStateChanged, const FMiniQuestStateChangeEvent&);
