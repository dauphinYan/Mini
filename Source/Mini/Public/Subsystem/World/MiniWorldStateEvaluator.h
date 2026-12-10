#pragma once

#include "Data/World/MiniWorldTypes.h"

class UMiniWorldDirectorConfig;

struct MINI_API FMiniWorldStateEvaluator
{
	// 求值快照
	static bool EvaluateWorld(const UMiniWorldDirectorConfig& Config, const FMiniWorldEvalContext& Context,
		FMiniWorldPresentationSnapshot& OutSnapshot);

	// 求值环境
	static bool EvaluateEnvironment(const UMiniWorldDirectorConfig& Config, const FMiniWorldEvalContext& Context,
		FMiniEnvironmentResolvedState& OutEnvState);

	// 求值角色
	static FMiniNpcResolvedState EvaluateNpc(const FMiniNpcScheduleDefinition& NpcDef, const FMiniWorldEvalContext& Context);

	// 求值物件
	static FMiniWorldObjectResolvedState EvaluateWorldObject(const FMiniWorldObjectDefinition& ObjDef,
		const FMiniWorldEvalContext& Context, const TMap<FGameplayTag, FMiniNpcResolvedState>& ResolvedNpcs);

	// 匹配条件
	static bool MatchesCondition(const FMiniWorldCondition& Condition, const FMiniWorldEvalContext& Context);

	// 匹配在岗
	static bool MatchesObjectCondition(const FMiniWorldObjectCondition& Condition, const FMiniWorldEvalContext& Context,
		const TMap<FGameplayTag, FMiniNpcResolvedState>& ResolvedNpcs);
};
