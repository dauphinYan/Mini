#pragma once

#include "Data/Quest/MiniQuestTypes.h"
#include "MiniHudTypes.generated.h"

struct FMiniTimeSnapshot;
class UMiniQuestSubsystem;

USTRUCT(BlueprintType)
struct FMiniHudTimeView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 Day = 1;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 Hour = 6;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag PeriodTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag WeatherTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText DayText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText TimeText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText PeriodText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText WeatherText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText CombinedClockText;
};

USTRUCT(BlueprintType)
struct FMiniHudQuestEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag QuestTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	EMiniQuestCategory Category = EMiniQuestCategory::OptionalDaily;
};

USTRUCT(BlueprintType)
struct FMiniHudQuestView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TArray<FMiniHudQuestEntry> ActiveQuests;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 CompletedKeyQuestCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 TotalKeyQuestCount = 0;
};

USTRUCT(BlueprintType)
struct FMiniHudQuestToast
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText QuestDisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	EMiniQuestState NewState = EMiniQuestState::Accepted;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText MessageText;
};

namespace MiniHud
{
	/** 格式化日程快照 */
	FMiniHudTimeView BuildTimeView(const FMiniTimeSnapshot& Snapshot);

	/** 收集并排序待办 */
	FMiniHudQuestView BuildQuestView(const UMiniQuestSubsystem& Quest);
}
