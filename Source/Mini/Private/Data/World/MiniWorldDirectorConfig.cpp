#include "Data/World/MiniWorldDirectorConfig.h"
#include "Data/MiniGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	bool AddUniqueTag(TSet<FGameplayTag>& Tags, const FGameplayTag& Tag, const FGameplayTag& Root)
	{
		if (Tag == Root || !Tag.MatchesTag(Root) || Tags.Contains(Tag))
		{
			return false;
		}

		Tags.Add(Tag);
		return true;
	}

	bool IsValidCondition(const FMiniWorldCondition& Condition)
	{
		return Condition.MinDay >= 0 && Condition.MaxDay >= 0
			&& (Condition.MaxDay == 0 || Condition.MinDay <= Condition.MaxDay);
	}
}

const FMiniEnvironmentSlotRule* UMiniWorldDirectorConfig::FindEnvironmentSlot(
	int32 Day, const FGameplayTag& PeriodTag) const
{
	return EnvironmentSlots.FindByPredicate([Day, &PeriodTag](const FMiniEnvironmentSlotRule& Slot)
	{
		return Slot.Day == Day && Slot.PeriodTag == PeriodTag;
	});
}

const FMiniEnvironmentPresetParams* UMiniWorldDirectorConfig::FindEnvironmentPreset(const FGameplayTag& PresetTag) const
{
	return EnvironmentPresets.FindByPredicate([&PresetTag](const FMiniEnvironmentPresetParams& Preset)
	{
		return Preset.PresetTag == PresetTag;
	});
}

const FMiniNpcScheduleDefinition* UMiniWorldDirectorConfig::FindNpcSchedule(const FGameplayTag& NpcTag) const
{
	return NpcSchedules.FindByPredicate([&NpcTag](const FMiniNpcScheduleDefinition& Schedule)
	{
		return Schedule.NpcTag == NpcTag;
	});
}

const FMiniWorldObjectDefinition* UMiniWorldDirectorConfig::FindWorldObjectDefinition(const FGameplayTag& ObjectTag) const
{
	return WorldObjects.FindByPredicate([&ObjectTag](const FMiniWorldObjectDefinition& Definition)
	{
		return Definition.ObjectTag == ObjectTag;
	});
}

bool UMiniWorldDirectorConfig::HasValidDefinitions() const
{
	TArray<FText> Errors;
	CollectDefinitionErrors(Errors);
	return Errors.IsEmpty();
}

void UMiniWorldDirectorConfig::CollectDefinitionErrors(TArray<FText>& OutErrors) const
{
	using namespace MiniGameplayTags;

	if (EnvironmentSlots.IsEmpty() || EnvironmentPresets.IsEmpty() || NpcSchedules.IsEmpty() || WorldObjects.IsEmpty())
	{
		OutErrors.Add(NSLOCTEXT("MiniWorld", "MissingDefinitions", "Define environment slots, presets, NPC schedules and world objects."));
	}

	const FGameplayTag PresetRoot = Env_Preset_MorningSunny.GetTag().RequestDirectParent();
	const FGameplayTag LocationRoot = Location_Plaza.GetTag().RequestDirectParent();
	const FGameplayTag NpcRoot = NPC_LaoTie.GetTag().RequestDirectParent();
	const FGameplayTag ObjectRoot = WorldObject_PlazaStreetLamp.GetTag().RequestDirectParent();

	TSet<FGameplayTag> PresetTags;
	for (const FMiniEnvironmentPresetParams& Preset : EnvironmentPresets)
	{
		if (!AddUniqueTag(PresetTags, Preset.PresetTag, PresetRoot))
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidPreset", "Invalid or duplicate environment preset {0}."),
				FText::FromString(Preset.PresetTag.ToString())));
		}
	}

	TMap<int32, TSet<FGameplayTag>> PeriodsByDay;
	for (const FMiniEnvironmentSlotRule& Slot : EnvironmentSlots)
	{
		const bool bValidPeriod = Slot.PeriodTag == Time_Period_Morning || Slot.PeriodTag == Time_Period_Afternoon
			|| Slot.PeriodTag == Time_Period_Night;
		TSet<FGameplayTag>& Periods = PeriodsByDay.FindOrAdd(Slot.Day);
		if (Slot.Day < 1 || Slot.Day > 4 || !bValidPeriod || Periods.Contains(Slot.PeriodTag)
			|| !PresetTags.Contains(Slot.PresetTag))
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidSlot",
				"Invalid or duplicate environment slot for day {0}, {1}. Check preset {2}."),
				FText::AsNumber(Slot.Day), FText::FromString(Slot.PeriodTag.ToString()),
				FText::FromString(Slot.PresetTag.ToString())));
		}
		Periods.Add(Slot.PeriodTag);
	}

	TSet<FGameplayTag> NpcTags;
	for (const FMiniNpcScheduleDefinition& Schedule : NpcSchedules)
	{
		if (!AddUniqueTag(NpcTags, Schedule.NpcTag, NpcRoot))
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidNpc", "Invalid or duplicate NPC {0}."),
				FText::FromString(Schedule.NpcTag.ToString())));
		}

		for (int32 Index = 0; Index < Schedule.Rules.Num(); ++Index)
		{
			const FMiniNpcScheduleRule& Rule = Schedule.Rules[Index];
			const bool bValidAnchor = Rule.AnchorLocationTag != LocationRoot && Rule.AnchorLocationTag.MatchesTag(LocationRoot);
			if (!IsValidCondition(Rule.Condition) || (Rule.bIsPresent && !bValidAnchor))
			{
				OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidNpcRule",
					"NPC {0}, rule {1}. Check the day bounds and the anchor for a present NPC."),
					FText::FromString(Schedule.NpcTag.ToString()), FText::AsNumber(Index + 1)));
			}
		}
	}

	TSet<FGameplayTag> ObjectTags;
	for (const FMiniWorldObjectDefinition& Definition : WorldObjects)
	{
		if (!AddUniqueTag(ObjectTags, Definition.ObjectTag, ObjectRoot))
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidObject", "Invalid or duplicate world object {0}."),
				FText::FromString(Definition.ObjectTag.ToString())));
		}

		for (int32 Index = 0; Index < Definition.Rules.Num(); ++Index)
		{
			const FMiniWorldObjectCondition& Condition = Definition.Rules[Index].Condition;
			const bool bHasNpc = Condition.RequiredPresentNpcTag.IsValid();
			const bool bHasArea = Condition.RequiredNpcAreaTag.IsValid();
			if (!IsValidCondition(Condition) || (bHasNpc && !NpcTags.Contains(Condition.RequiredPresentNpcTag))
				|| (bHasArea && (!bHasNpc || Condition.RequiredNpcAreaTag == LocationRoot
					|| !Condition.RequiredNpcAreaTag.MatchesTag(LocationRoot))))
			{
				OutErrors.Add(FText::Format(NSLOCTEXT("MiniWorld", "InvalidObjectRule",
					"World object {0}, rule {1}. Check the day bounds, required NPC and required area."),
					FText::FromString(Definition.ObjectTag.ToString()), FText::AsNumber(Index + 1)));
			}
		}
	}
}

#if WITH_EDITOR
EDataValidationResult UMiniWorldDirectorConfig::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult ParentResult = Super::IsDataValid(Context);
	TArray<FText> Errors;
	CollectDefinitionErrors(Errors);

	for (const FText& Error : Errors)
	{
		Context.AddError(Error);
	}

	return ParentResult == EDataValidationResult::Invalid || !Errors.IsEmpty()
		? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif
