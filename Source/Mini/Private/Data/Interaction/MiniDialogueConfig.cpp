#include "Data/Interaction/MiniDialogueConfig.h"
#include "Data/MiniGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace MiniDialogueValidation
{
	bool IsChildTag(const FGameplayTag& Tag, const FGameplayTag& Root)
	{
		return Tag.IsValid() && Tag != Root && Tag.MatchesTag(Root);
	}

	bool IsTargetTag(const FGameplayTag& Tag)
	{
		using namespace MiniGameplayTags;
		return IsChildTag(Tag, NPC_LaoTie.GetTag().RequestDirectParent())
			|| IsChildTag(Tag, Interactable_Bed.GetTag().RequestDirectParent());
	}

	bool IsQuestTag(const FGameplayTag& Tag)
	{
		return IsChildTag(Tag, MiniGameplayTags::Quest_RepairStreetLamp.GetTag().RequestDirectParent());
	}

	bool IsValidCondition(const FMiniDialogueCondition& Condition)
	{
		const FMiniWorldCondition& Range = Condition.WorldCondition;
		const bool bValidRange = (Range.MinDay == 0 && Range.MaxDay == 0)
			|| (Range.MinDay >= 1 && Range.MinDay <= Range.MaxDay);
		return bValidRange && !Condition.QuestRequirements.ContainsByPredicate([](const FMiniQuestStateRequirement& Requirement)
		{
			return !IsQuestTag(Requirement.QuestTag) || Requirement.AllowedStates.IsEmpty();
		});
	}

	template<typename ReportErrorType>
	bool ValidateDefinitions(const UMiniDialogueConfig& Config, ReportErrorType ReportError)
	{
		bool bValid = true;
		const auto Check = [&bValid, &ReportError](bool bPass, const FString& Message)
		{
			if (!bPass)
			{
				bValid = false;
				ReportError(Message);
			}
		};

		Check(!Config.InteractableMetas.IsEmpty(), TEXT("Define at least one interactable."));
		TSet<FGameplayTag> TargetTags;
		for (const FMiniInteractableMetaConfig& Meta : Config.InteractableMetas)
		{
			Check(IsTargetTag(Meta.TargetTag) && !TargetTags.Contains(Meta.TargetTag),
				FString::Printf(TEXT("Invalid or duplicate interactable tag: %s."), *Meta.TargetTag.ToString()));
			TargetTags.Add(Meta.TargetTag);
		}

		TSet<FName> EntryIds;
		for (const FMiniDialogueEntry& Entry : Config.DialogueEntries)
		{
			const FString Name = Entry.EntryId.ToString();
			Check(!Entry.EntryId.IsNone() && !EntryIds.Contains(Entry.EntryId),
				FString::Printf(TEXT("Invalid or duplicate dialogue entry ID: %s."), *Name));
			EntryIds.Add(Entry.EntryId);
			Check(IsTargetTag(Entry.TargetTag) && TargetTags.Contains(Entry.TargetTag),
				FString::Printf(TEXT("Entry %s requires interactable metadata."), *Name));
			Check(IsValidCondition(Entry.Condition), FString::Printf(TEXT("Entry %s has an invalid condition."), *Name));

			for (int32 Index = 0; Index < Entry.Options.Num(); ++Index)
			{
				const FMiniDialogueOptionConfig& Option = Entry.Options[Index];
				const FString Label = FString::Printf(TEXT("Entry %s option %d"), *Name, Index + 1);
				Check(IsValidCondition(Option.Condition), Label + TEXT(" has an invalid condition."));
				if (Option.ActionType == EMiniDialogueOptionAction::AcceptQuest
					|| Option.ActionType == EMiniDialogueOptionAction::ExecuteQuest)
				{
					Check(IsQuestTag(Option.TargetQuestTag), Label + TEXT(" requires a Quest tag."));
				}
				if (Option.ActionType == EMiniDialogueOptionAction::GoToEntry || !Option.NextEntryId.IsNone())
				{
					const FMiniDialogueEntry* Next = Config.FindEntryById(Option.NextEntryId);
					Check(Next && Next != &Entry && Next->TargetTag == Entry.TargetTag,
						Label + TEXT(" requires a different entry for the same target."));
				}
			}
		}
		return bValid;
	}
}

const FMiniInteractableMetaConfig* UMiniDialogueConfig::FindInteractableMeta(const FGameplayTag& TargetTag) const
{
	return InteractableMetas.FindByPredicate([&TargetTag](const FMiniInteractableMetaConfig& Meta)
	{
		return Meta.TargetTag == TargetTag;
	});
}

const FMiniDialogueEntry* UMiniDialogueConfig::FindEntryById(FName EntryId) const
{
	return DialogueEntries.FindByPredicate([EntryId](const FMiniDialogueEntry& Entry)
	{
		return Entry.EntryId == EntryId;
	});
}

void UMiniDialogueConfig::CollectEntryPointsForTarget(const FGameplayTag& TargetTag,
	TArray<const FMiniDialogueEntry*>& OutEntries) const
{
	OutEntries.Reset();
	for (const FMiniDialogueEntry& Entry : DialogueEntries)
	{
		if (Entry.bEntryPoint && Entry.TargetTag == TargetTag)
		{
			OutEntries.Add(&Entry);
		}
	}
}

bool UMiniDialogueConfig::HasValidDefinitions() const
{
	return MiniDialogueValidation::ValidateDefinitions(*this, [](const FString&) {});
}

#if WITH_EDITOR
EDataValidationResult UMiniDialogueConfig::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Parent = Super::IsDataValid(Context);
	const bool bValid = MiniDialogueValidation::ValidateDefinitions(*this, [&Context](const FString& Message)
	{
		Context.AddError(FText::FromString(Message));
	});
	return bValid && Parent != EDataValidationResult::Invalid ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
