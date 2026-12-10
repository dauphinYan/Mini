#pragma once

#include "Data/Quest/MiniQuestTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MiniQuestSubsystem.generated.h"

class UMiniQuestConfig;
class UMiniTimeSubsystem;
struct FMiniTimeChangeEvent;

UCLASS()
class MINI_API UMiniQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 加载配置并监听时间变化
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 解除订阅并清理任务状态
	virtual void Deinitialize() override;

public:
	// 在有效接取时段接受任务
	bool AcceptQuest(const FGameplayTag& QuestTag);

	// 将已接取任务标记为完成
	bool CompleteQuest(const FGameplayTag& QuestTag);

	// 强制设置状态并广播变更
	bool SetQuestStateDebug(const FGameplayTag& QuestTag, EMiniQuestState TargetState);

	// 将全部任务恢复为未接取
	bool ResetQuests();

public:
	// 查询指定任务的当前状态
	EMiniQuestState GetQuestState(const FGameplayTag& QuestTag) const;

	// 查询指定任务的只读定义
	const FMiniQuestDefinition* GetQuestDefinition(const FGameplayTag& QuestTag) const;

	// 仅在指定时段开放接取
	bool CanAcceptQuest(const FGameplayTag& QuestTag) const;

	// 已接任务到期前均可完成
	bool CanCompleteQuest(const FGameplayTag& QuestTag) const;

	// 判断当前时段是否允许接取
	bool IsQuestInValidWindow(const FGameplayTag& QuestTag) const;

	// 判断是否超过最后有效时段
	bool IsQuestWindowPassed(const FGameplayTag& QuestTag) const;

	// 由任务完成状态判断因果
	bool HasCausalFlag(const FGameplayTag& CausalTag) const;

	// 收集已完成任务的因果标记
	FGameplayTagContainer GetActiveCausalTags() const;

	// 统计已完成的关键任务数
	int32 GetCompletedKeyQuestCount() const;

	// 统计配置中的关键任务总数
	int32 GetTotalKeyQuestCount() const;

	// 列出角色当前可提供的任务
	void GetAcceptableQuestsForNpc(const FGameplayTag& NpcTag, TArray<FGameplayTag>& OutQuestTags) const;

	// 按执行物件查找关联任务
	FGameplayTag FindQuestForExecutionObject(const FGameplayTag& ObjectTag) const;

	// 按配置顺序列出任务标识
	void GetAllQuestTags(TArray<FGameplayTag>& OutQuestTags) const;

	// 检查任务配置是否可用
	bool HasValidConfig() const;

public:
	FOnMiniQuestStateChanged OnQuestStateChanged;

private:
	void HandleTimeChanged(const FMiniTimeChangeEvent& TimeEvent);

	void EvaluateExpiredQuests();

	bool ApplyQuestState(const FGameplayTag& QuestTag, EMiniQuestState NewState, EMiniQuestChangeReason Reason, bool bForceBroadcast);

	bool TryIsQuestWindowPassed(const FMiniQuestDefinition& Quest, bool& bOutPassed) const;

	bool TryGetSlotSortKey(int32 Day, const FGameplayTag& PeriodTag, int32& OutSortKey) const;

	bool EnsureConfigValid(const TCHAR* ContextName) const;

private:
	TMap<FGameplayTag, EMiniQuestState> QuestStates;

	UPROPERTY(Transient)
	TObjectPtr<const UMiniQuestConfig> QuestConfig;

	TWeakObjectPtr<UMiniTimeSubsystem> TimeSubsystem;

	FDelegateHandle TimeChangedHandle;
};
