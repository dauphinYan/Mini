#include "Data/Quest/MiniQuestConfig.h"

#if WITH_EDITOR
#include "Data/MiniGameplayTags.h"
#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Data/Time/MiniTimeSettings.h"
#include "Misc/DataValidation.h"

namespace
{
	bool IsChildTag(const FGameplayTag& Tag, const FGameplayTag& RootTag)
	{
		return Tag.IsValid() && Tag != RootTag && Tag.MatchesTag(RootTag);
	}

	bool AddUniqueTag(TSet<FGameplayTag>& Tags, const FGameplayTag& Tag)
	{
		bool bDuplicate = false;
		Tags.Add(Tag, &bDuplicate);
		return !bDuplicate;
	}
}
#endif

const FMiniQuestDefinition* UMiniQuestConfig::FindQuestDefinition(const FGameplayTag& QuestTag) const
{
	return Quests.FindByPredicate([&QuestTag](const FMiniQuestDefinition& Quest)
	{
		return Quest.QuestTag == QuestTag;
	});
}

const FMiniQuestDefinition* UMiniQuestConfig::FindQuestByExecutionObject(const FGameplayTag& ObjectTag) const
{
	return Quests.FindByPredicate([&ObjectTag](const FMiniQuestDefinition& Quest)
	{
		return ObjectTag.IsValid() && Quest.ExecutionObjectTag == ObjectTag;
	});
}

const FMiniQuestDefinition* UMiniQuestConfig::FindQuestByCausalTag(const FGameplayTag& CausalTag) const
{
	return Quests.FindByPredicate([&CausalTag](const FMiniQuestDefinition& Quest)
	{
		return CausalTag.IsValid() && Quest.GrantedCausalTag == CausalTag;
	});
}

void UMiniQuestConfig::GetQuestsByAcceptNpc(const FGameplayTag& NpcTag,
	TArray<const FMiniQuestDefinition*>& OutDefinitions) const
{
	OutDefinitions.Reset();
	for (const FMiniQuestDefinition& Quest : Quests)
	{
		if (Quest.AcceptNpcTags.HasTagExact(NpcTag))
		{
			OutDefinitions.Add(&Quest);
		}
	}
}

bool UMiniQuestConfig::HasValidDefinitions() const
{
	TSet<FGameplayTag> QuestTags;
	for (const FMiniQuestDefinition& Quest : Quests)
	{
		if (!Quest.QuestTag.IsValid() || Quest.ValidTimeSlots.IsEmpty() || Quest.ExecutionCostHours < 1)
		{
			return false;
		}

		QuestTags.Add(Quest.QuestTag);
	}

	return !Quests.IsEmpty() && QuestTags.Num() == Quests.Num();
}

#if WITH_EDITOR
EDataValidationResult UMiniQuestConfig::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult ParentResult = Super::IsDataValid(Context);
	if (Quests.IsEmpty())
	{
		Context.AddError(NSLOCTEXT("MiniQuest", "EmptyQuests", "Define at least one quest."));
		return EDataValidationResult::Invalid;
	}

	const FGameplayTag QuestRoot = MiniGameplayTags::Quest_RepairStreetLamp.GetTag().RequestDirectParent();
	const FGameplayTag ObjectRoot = MiniGameplayTags::Interactable_BrokenStreetLamp.GetTag().RequestDirectParent();
	const FGameplayTag CausalRoot = MiniGameplayTags::Causal_StreetLampRepaired.GetTag().RequestDirectParent();
	const FGameplayTag NpcRoot = MiniGameplayTags::NPC_LaoTie.GetTag().RequestDirectParent();
	const FGameplayTag PeriodRoot = MiniGameplayTags::Time_Period_Morning.GetTag().RequestDirectParent();
	const UMiniDailyScheduleConfig* Schedule = GetDefault<UMiniTimeSettings>()->DailyScheduleConfig.LoadSynchronous();

	TSet<FGameplayTag> QuestTags;
	TSet<FGameplayTag> ObjectTags;
	TSet<FGameplayTag> CausalTags;
	for (int32 Index = 0; Index < Quests.Num(); ++Index)
	{
		const FMiniQuestDefinition& Quest = Quests[Index];
		const auto AddFieldError = [&Context, &Quest, Index](const FText& Detail)
		{
			Context.AddError(FText::Format(NSLOCTEXT("MiniQuest", "QuestFieldError", "Quest row {0} ({1}). {2}"),
				FText::AsNumber(Index + 1), FText::FromString(Quest.QuestTag.ToString()), Detail));
		};

		if (!IsChildTag(Quest.QuestTag, QuestRoot) || !AddUniqueTag(QuestTags, Quest.QuestTag))
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "InvalidQuestTag", "Quest Tag must be a unique Quest tag."));
		}

		if (!IsChildTag(Quest.ExecutionObjectTag, ObjectRoot) || !AddUniqueTag(ObjectTags, Quest.ExecutionObjectTag))
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "InvalidObjectTag", "Execution Object Tag must be a unique Interactable tag."));
		}

		if (Quest.GrantedCausalTag.IsValid()
			&& (!IsChildTag(Quest.GrantedCausalTag, CausalRoot) || !AddUniqueTag(CausalTags, Quest.GrantedCausalTag)))
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "InvalidCausalTag", "Granted Causal Tag must be empty or a unique Causal tag."));
		}

		bool bValidNpcTags = !Quest.AcceptNpcTags.IsEmpty();
		for (const FGameplayTag& NpcTag : Quest.AcceptNpcTags)
		{
			bValidNpcTags &= IsChildTag(NpcTag, NpcRoot);
		}
		if (!bValidNpcTags)
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "InvalidNpcTags", "Accept NPC Tags must contain at least one NPC tag and only NPC tags."));
		}

		if (Quest.ExecutionCostHours < 1)
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "InvalidCost", "Execution Cost Hours must be at least 1."));
		}

		if (Quest.ValidTimeSlots.IsEmpty())
		{
			AddFieldError(NSLOCTEXT("MiniQuest", "MissingSlots", "Define at least one valid time slot."));
		}

		TMap<int32, TSet<FGameplayTag>> PeriodsByDay;
		for (const FMiniQuestTimeSlot& Slot : Quest.ValidTimeSlots)
		{
			int32 PeriodStartHour;
			const bool bOutsideSchedule = Schedule && (Slot.Day < Schedule->MinDay || Slot.Day > Schedule->MaxDay
				|| !Schedule->FindPeriodStartHour(Slot.PeriodTag, PeriodStartHour));
			if (Slot.Day < 1 || bOutsideSchedule || !IsChildTag(Slot.PeriodTag, PeriodRoot)
				|| !AddUniqueTag(PeriodsByDay.FindOrAdd(Slot.Day), Slot.PeriodTag))
			{
				AddFieldError(FText::Format(NSLOCTEXT("MiniQuest", "InvalidSlot", "Day {0}, period {1} is invalid or duplicated."),
					FText::AsNumber(Slot.Day), FText::FromString(Slot.PeriodTag.ToString())));
			}
		}
	}

	return ParentResult == EDataValidationResult::Invalid || Context.GetNumErrors() > 0
		? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif
