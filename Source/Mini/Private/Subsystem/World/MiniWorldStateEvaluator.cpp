#include "Subsystem/World/MiniWorldStateEvaluator.h"
#include "Data/World/MiniWorldDirectorConfig.h"

namespace
{
	int32 GetDayRange(const FMiniWorldCondition& Condition)
	{
		const int32 FirstDay = FMath::Max(1, Condition.MinDay);
		const int32 LastDay = Condition.MaxDay == 0 ? MAX_int32 : Condition.MaxDay;
		return LastDay - FirstDay;
	}

	template <typename RuleType>
	bool ShouldReplaceRule(const RuleType& Candidate, const RuleType* Current)
	{
		if (!Current || Candidate.Priority != Current->Priority)
		{
			return !Current || Candidate.Priority > Current->Priority;
		}

		return GetDayRange(Candidate.Condition) <= GetDayRange(Current->Condition);
	}
}

bool FMiniWorldStateEvaluator::EvaluateWorld(const UMiniWorldDirectorConfig& Config,
	const FMiniWorldEvalContext& Context, FMiniWorldPresentationSnapshot& OutSnapshot)
{
	FMiniWorldPresentationSnapshot Snapshot;
	Snapshot.Context = Context;
	if (!EvaluateEnvironment(Config, Context, Snapshot.EnvironmentState))
	{
		return false;
	}

	for (const FMiniNpcScheduleDefinition& Definition : Config.NpcSchedules)
	{
		Snapshot.NpcStates.Add(Definition.NpcTag, EvaluateNpc(Definition, Context));
	}

	for (const FMiniWorldObjectDefinition& Definition : Config.WorldObjects)
	{
		Snapshot.ObjectStates.Add(Definition.ObjectTag, EvaluateWorldObject(Definition, Context, Snapshot.NpcStates));
	}

	OutSnapshot = MoveTemp(Snapshot);
	return true;
}

bool FMiniWorldStateEvaluator::EvaluateEnvironment(const UMiniWorldDirectorConfig& Config,
	const FMiniWorldEvalContext& Context, FMiniEnvironmentResolvedState& OutEnvState)
{
	const FMiniEnvironmentSlotRule* Slot = Config.FindEnvironmentSlot(Context.Day, Context.PeriodTag);
	if (!Slot || !Config.FindEnvironmentPreset(Slot->PresetTag))
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Missing environment slot or preset: day %d, period %s."),
			Context.Day, *Context.PeriodTag.ToString());
		ensureMsgf(false, TEXT("Configure the environment slot and preset for this day and period."));
		return false;
	}

	OutEnvState = {Slot->PresetTag, Slot->bEnableRainFx, Slot->bEnableFestivalFx};
	return true;
}

FMiniNpcResolvedState FMiniWorldStateEvaluator::EvaluateNpc(const FMiniNpcScheduleDefinition& NpcDef,
	const FMiniWorldEvalContext& Context)
{
	const FMiniNpcScheduleRule* MatchedRule = nullptr;
	for (const FMiniNpcScheduleRule& Rule : NpcDef.Rules)
	{
		if (MatchesCondition(Rule.Condition, Context) && ShouldReplaceRule(Rule, MatchedRule))
		{
			MatchedRule = &Rule;
		}
	}

	FMiniNpcResolvedState State;
	State.NpcTag = NpcDef.NpcTag;
	if (MatchedRule)
	{
		State.bIsPresent = MatchedRule->bIsPresent;
		if (State.bIsPresent)
		{
			State.AnchorLocationTag = MatchedRule->AnchorLocationTag;
		}
		State.NpcStateTag = MatchedRule->NpcStateTag;
		State.StatusLabel = MatchedRule->StatusLabel;
		State.MatchedPriority = MatchedRule->Priority;
	}

	return State;
}

FMiniWorldObjectResolvedState FMiniWorldStateEvaluator::EvaluateWorldObject(const FMiniWorldObjectDefinition& ObjDef,
	const FMiniWorldEvalContext& Context, const TMap<FGameplayTag, FMiniNpcResolvedState>& ResolvedNpcs)
{
	const FMiniWorldObjectStateRule* MatchedRule = nullptr;
	for (const FMiniWorldObjectStateRule& Rule : ObjDef.Rules)
	{
		if (MatchesObjectCondition(Rule.Condition, Context, ResolvedNpcs) && ShouldReplaceRule(Rule, MatchedRule))
		{
			MatchedRule = &Rule;
		}
	}

	if (MatchedRule)
	{
		return {ObjDef.ObjectTag, MatchedRule->bVisible, MatchedRule->bLit, MatchedRule->bFxActive, MatchedRule->Priority};
	}

	return {ObjDef.ObjectTag, ObjDef.DefaultVisible, ObjDef.DefaultLit, ObjDef.DefaultFxActive};
}

bool FMiniWorldStateEvaluator::MatchesCondition(const FMiniWorldCondition& Condition, const FMiniWorldEvalContext& Context)
{
	return Context.Day >= Condition.MinDay && (Condition.MaxDay == 0 || Context.Day <= Condition.MaxDay)
		&& (Condition.RequiredPeriodTags.IsEmpty() || Context.PeriodTag.MatchesAny(Condition.RequiredPeriodTags))
		&& (Condition.RequiredWeatherTags.IsEmpty() || Context.WeatherTag.MatchesAny(Condition.RequiredWeatherTags))
		&& Context.ActiveCausalTags.HasAll(Condition.RequiredCausalTags)
		&& !Context.ActiveCausalTags.HasAny(Condition.BlockedCausalTags);
}

bool FMiniWorldStateEvaluator::MatchesObjectCondition(const FMiniWorldObjectCondition& Condition,
	const FMiniWorldEvalContext& Context, const TMap<FGameplayTag, FMiniNpcResolvedState>& ResolvedNpcs)
{
	if (!MatchesCondition(Condition, Context))
	{
		return false;
	}

	if (!Condition.RequiredPresentNpcTag.IsValid())
	{
		return !Condition.RequiredNpcAreaTag.IsValid();
	}

	const FMiniNpcResolvedState* Npc = ResolvedNpcs.Find(Condition.RequiredPresentNpcTag);
	return Npc && Npc->bIsPresent
		&& (!Condition.RequiredNpcAreaTag.IsValid() || Npc->AnchorLocationTag.MatchesTag(Condition.RequiredNpcAreaTag));
}
