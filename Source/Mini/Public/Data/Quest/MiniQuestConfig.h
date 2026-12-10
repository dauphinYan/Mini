#pragma once

#include "Engine/DataAsset.h"
#include "MiniQuestTypes.h"
#include "MiniQuestConfig.generated.h"

UCLASS()
class MINI_API UMiniQuestConfig : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 检查任务字段与重复配置
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

public:
	// 按任务标识查找静态定义
	const FMiniQuestDefinition* FindQuestDefinition(const FGameplayTag& QuestTag) const;

	// 按执行物件查找任务定义
	const FMiniQuestDefinition* FindQuestByExecutionObject(const FGameplayTag& ObjectTag) const;

	// 按因果标记查找任务定义
	const FMiniQuestDefinition* FindQuestByCausalTag(const FGameplayTag& CausalTag) const;

	// 列出角色负责接取的任务
	void GetQuestsByAcceptNpc(const FGameplayTag& NpcTag, TArray<const FMiniQuestDefinition*>& OutDefinitions) const;

	// 检查运行所需的基本字段
	bool HasValidDefinitions() const;

public:
	/** 全部任务的静态配置 */
	UPROPERTY(EditAnywhere, Category = "Quest")
	TArray<FMiniQuestDefinition> Quests;
};
