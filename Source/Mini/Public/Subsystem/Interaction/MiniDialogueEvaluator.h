#pragma once

#include "Data/Interaction/MiniInteractionTypes.h"

class UMiniDialogueConfig;

struct MINI_API FMiniDialogueEvaluator
{
	/** 匹配世界及任务条件 */
	static bool MatchesCondition(const FMiniDialogueCondition& Condition, const FMiniDialogueEvalContext& Context);

	/** 选取最优对白入口 */
	static const FMiniDialogueEntry* SelectBestEntry(const UMiniDialogueConfig& Config, const FGameplayTag& TargetTag,
		const FMiniDialogueEvalContext& Context);

	/** 组装对白和操作选项 */
	static bool BuildDialogueView(const UMiniDialogueConfig& Config, const FGameplayTag& InteractableTypeTag,
		const FGameplayTag& TargetTag, const FMiniDialogueEntry* Entry, const FMiniDialogueEvalContext& Context,
		FMiniActiveDialogueView& OutView);

	/** 生成当前交互提示 */
	static FText BuildInteractionPrompt(const UMiniDialogueConfig& Config, const FGameplayTag& InteractableTypeTag,
		const FGameplayTag& TargetTag, const FMiniDialogueEvalContext& Context);
};
