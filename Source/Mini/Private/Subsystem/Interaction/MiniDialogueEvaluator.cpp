#include "Subsystem/Interaction/MiniDialogueEvaluator.h"
#include "Data/Interaction/MiniDialogueConfig.h"
#include "Subsystem/World/MiniWorldStateEvaluator.h"

#define LOCTEXT_NAMESPACE "MiniDialogue"

namespace
{
	using EAction = EMiniDialogueOptionAction;
	using EType = EMiniInteractableType;

	int32 GetDayRangeWidth(const FMiniDialogueEntry& Entry)
	{
		const FMiniWorldCondition& Range = Entry.Condition.WorldCondition;
		return Range.MaxDay == 0 ? MAX_int32 : Range.MaxDay - Range.MinDay;
	}

	FText GetObservation(EType Type, const FMiniDialogueEvalContext& Context)
	{
		switch (Type)
		{
		case EType::QuestObject:
			if (const EMiniQuestState* State = Context.QuestStates.Find(Context.BoundObjectQuestTag))
			{
				switch (*State)
				{
				case EMiniQuestState::NotAccepted:
					return LOCTEXT("QuestNotAccepted", "先向村民接取任务。");
				case EMiniQuestState::Accepted:
					return LOCTEXT("QuestAccepted", "要开始做这件事吗？");
				case EMiniQuestState::Completed:
					return LOCTEXT("QuestCompleted", "这里的活已经做完了。");
				case EMiniQuestState::Expired:
					return LOCTEXT("QuestExpired", "已经错过了动手的时机。");
				}
			}
			return LOCTEXT("QuestObject", "你查看了这个物件。");
		case EType::Bed:
			return LOCTEXT("RestQuestion", "要休息到下一个时段吗？");
		case EType::FestivalPoint:
			return LOCTEXT("FestivalQuestion", "灯火祭已经开始。要加入大家吗？");
		case EType::NoticeBoard:
			return LOCTEXT("Notice", "灯火祭将在第四天夜晚于广场举行。");
		case EType::Npc:
			return LOCTEXT("Greeting", "你好，灯火祭快到了。");
		}
		return FText::GetEmpty();
	}

	bool ResolveOption(EType Type, const FMiniDialogueEvalContext& Context, FMiniDialogueResolvedOption& Option)
	{
		const FMiniQuestDefinition* Quest = Context.QuestDefinitions.Find(Option.TargetQuestTag);
		switch (Option.ActionType)
		{
		case EAction::Close:
		case EAction::GoToEntry:
			return !Option.DisplayText.IsEmpty();
		case EAction::AcceptQuest:
			if (Type != EType::Npc || !Quest || !Context.AcceptableQuestTags.Contains(Option.TargetQuestTag))
			{
				return false;
			}
			if (Option.DisplayText.IsEmpty())
			{
				Option.DisplayText = FText::Format(LOCTEXT("Accept", "接取：{0}"), Quest->DisplayName);
			}
			return true;
		case EAction::ExecuteQuest:
			if (Type != EType::QuestObject || !Quest || !Context.bCanCompleteBoundQuest
				|| Option.TargetQuestTag != Context.BoundObjectQuestTag || Quest->ExecutionCostHours <= 0)
			{
				return false;
			}
			Option.CostHours = Quest->ExecutionCostHours;
			if (Option.DisplayText.IsEmpty())
			{
				Option.DisplayText = Quest->DisplayName;
			}
			break;
		case EAction::RestToNextPeriod:
			if (Type != EType::Bed || !Context.RestPreview.bCanRest || Context.bIsFinalFestivalNight)
			{
				return false;
			}
			Option.CostHours = Context.RestPreview.CostHours;
			if (Option.DisplayText.IsEmpty())
			{
				Option.DisplayText = LOCTEXT("Rest", "休息");
			}
			break;
		case EAction::TriggerFestivalEnding:
			if (Type != EType::FestivalPoint || !Context.bIsFinalFestivalNight)
			{
				return false;
			}
			if (Option.DisplayText.IsEmpty())
			{
				Option.DisplayText = LOCTEXT("Festival", "参加灯火祭");
			}
			return true;
		}

		Option.LabelWithoutCost = Option.DisplayText;
		Option.DisplayText = FText::Format(LOCTEXT("WithCost", "{0}（{1} 小时）"),
			Option.DisplayText, FText::AsNumber(Option.CostHours));
		return true;
	}
}

bool FMiniDialogueEvaluator::MatchesCondition(const FMiniDialogueCondition& Condition, const FMiniDialogueEvalContext& Context)
{
	if (!FMiniWorldStateEvaluator::MatchesCondition(Condition.WorldCondition, Context.WorldContext))
	{
		return false;
	}

	for (const FMiniQuestStateRequirement& Requirement : Condition.QuestRequirements)
	{
		const EMiniQuestState* State = Context.QuestStates.Find(Requirement.QuestTag);
		if (!State || !Requirement.AllowedStates.Contains(*State))
		{
			return false;
		}
	}
	return true;
}

const FMiniDialogueEntry* FMiniDialogueEvaluator::SelectBestEntry(const UMiniDialogueConfig& Config,
	const FGameplayTag& TargetTag, const FMiniDialogueEvalContext& Context)
{
	TArray<const FMiniDialogueEntry*> Candidates;
	Config.CollectEntryPointsForTarget(TargetTag, Candidates);
	const FMiniDialogueEntry* Best = nullptr;

	for (const FMiniDialogueEntry* Candidate : Candidates)
	{
		if (MatchesCondition(Candidate->Condition, Context)
			&& (!Best || Candidate->Priority > Best->Priority
				|| (Candidate->Priority == Best->Priority && GetDayRangeWidth(*Candidate) <= GetDayRangeWidth(*Best))))
		{
			Best = Candidate;
		}
	}
	return Best;
}

bool FMiniDialogueEvaluator::BuildDialogueView(const UMiniDialogueConfig& Config, EType Type, const FGameplayTag& TargetTag,
	const FMiniDialogueEntry* Entry, const FMiniDialogueEvalContext& Context, FMiniActiveDialogueView& OutView)
{
	OutView = {};
	if (!TargetTag.IsValid() || (Type == EType::FestivalPoint && !Context.bIsFinalFestivalNight))
	{
		return false;
	}

	OutView.TargetTag = TargetTag;
	const FMiniInteractableMetaConfig* Meta = Config.FindInteractableMeta(TargetTag);
	OutView.SpeakerName = Context.DisplayNameOverride;
	if (OutView.SpeakerName.IsEmpty() && Meta)
	{
		OutView.SpeakerName = Meta->DisplayName;
	}
	if (OutView.SpeakerName.IsEmpty())
	{
		OutView.SpeakerName = FText::FromName(TargetTag.GetTagName());
	}
	if (Entry)
	{
		OutView.EntryId = Entry->EntryId;
		OutView.BodyText = Entry->BodyText;
		if (!Entry->SpeakerNameOverride.IsEmpty())
		{
			OutView.SpeakerName = Entry->SpeakerNameOverride;
		}
	}

	const bool bFinalNightBed = Type == EType::Bed && Context.bIsFinalFestivalNight;
	if (bFinalNightBed)
	{
		OutView.BodyText = LOCTEXT("FinalNightBed", "请前往广场参加灯火祭。");
	}
	else if (OutView.BodyText.IsEmpty())
	{
		OutView.BodyText = GetObservation(Type, Context);
	}

	const auto AddOption = [&OutView, &Context, Type](EAction Action, const FGameplayTag& QuestTag,
		FName Next = NAME_None, const FText& Label = FText::GetEmpty())
	{
		FMiniDialogueResolvedOption Option{OutView.Options.Num(), Label, Action, QuestTag, Next};
		if (ResolveOption(Type, Context, Option))
		{
			OutView.Options.Add(MoveTemp(Option));
		}
	};

	if (Entry && !bFinalNightBed)
	{
		for (const FMiniDialogueOptionConfig& Option : Entry->Options)
		{
			if (!MatchesCondition(Option.Condition, Context))
			{
				continue;
			}
			if (Option.ActionType == EAction::GoToEntry)
			{
				const FMiniDialogueEntry* Next = Config.FindEntryById(Option.NextEntryId);
				if (!Next || !MatchesCondition(Next->Condition, Context))
				{
					continue;
				}
			}
			AddOption(Option.ActionType, Option.TargetQuestTag, Option.NextEntryId, Option.Label);
		}
	}

	const auto HasOption = [&OutView](EAction Action, const FGameplayTag& QuestTag = {})
	{
		return OutView.Options.ContainsByPredicate([Action, &QuestTag](const FMiniDialogueResolvedOption& Option)
		{
			return Option.ActionType == Action
				&& (!QuestTag.IsValid() || QuestTag == Option.TargetQuestTag);
		});
	};

	if (!bFinalNightBed && (!Entry || Entry->bAutoAppendDynamicOptions))
	{
		switch (Type)
		{
		case EType::Npc:
			for (const FGameplayTag& QuestTag : Context.AcceptableQuestTags)
			{
				if (!HasOption(EAction::AcceptQuest, QuestTag))
				{
					AddOption(EAction::AcceptQuest, QuestTag);
				}
			}
			break;
		case EType::QuestObject:
			if (!HasOption(EAction::ExecuteQuest, Context.BoundObjectQuestTag))
			{
				AddOption(EAction::ExecuteQuest, Context.BoundObjectQuestTag);
			}
			break;
		case EType::Bed:
			if (!HasOption(EAction::RestToNextPeriod))
			{
				AddOption(EAction::RestToNextPeriod, {});
			}
			break;
		case EType::FestivalPoint:
			if (!HasOption(EAction::TriggerFestivalEnding))
			{
				AddOption(EAction::TriggerFestivalEnding, {});
			}
			break;
		case EType::NoticeBoard:
			break;
		}
	}

	if (!HasOption(EAction::Close))
	{
		AddOption(EAction::Close, {}, NAME_None, LOCTEXT("Close", "离开"));
	}
	return true;
}

FText FMiniDialogueEvaluator::BuildInteractionPrompt(const UMiniDialogueConfig& Config, EType Type,
	const FGameplayTag& TargetTag, const FMiniDialogueEvalContext& Context)
{
	FMiniActiveDialogueView View;
	if (!BuildDialogueView(Config, Type, TargetTag, SelectBestEntry(Config, TargetTag, Context), Context, View))
	{
		return FText::GetEmpty();
	}

	const FMiniInteractableMetaConfig* Meta = Config.FindInteractableMeta(TargetTag);
	FText Name = Context.DisplayNameOverride;
	if (Name.IsEmpty())
	{
		Name = Meta && !Meta->DisplayName.IsEmpty() ? Meta->DisplayName : FText::FromName(TargetTag.GetTagName());
	}
	if (Type == EType::Bed && Context.bIsFinalFestivalNight)
	{
		return LOCTEXT("FinalNightPrompt", "E  查看床铺 · 请前往广场参加灯火祭");
	}

	if (Meta && !Meta->InteractPromptFormat.IsEmpty())
	{
		return FText::Format(Meta->InteractPromptFormat, Name);
	}

	const FMiniDialogueResolvedOption* Action = View.Options.FindByPredicate([](const FMiniDialogueResolvedOption& Option)
	{
		return Option.CostHours > 0 || Option.ActionType == EAction::TriggerFestivalEnding;
	});
	if (Action)
	{
		return FText::Format(LOCTEXT("ActionPrompt", "E  {0}"), Action->DisplayText);
	}

	return FText::Format(Type == EType::Npc ? LOCTEXT("TalkPrompt", "E  与{0}交谈") : LOCTEXT("ViewPrompt", "E  查看{0}"), Name);
}

#undef LOCTEXT_NAMESPACE
