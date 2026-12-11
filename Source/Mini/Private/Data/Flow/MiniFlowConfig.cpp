#include "Data/Flow/MiniFlowConfig.h"
#include "Data/MiniGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	constexpr int32 MaxKeyQuestCount = 3;
}

bool UMiniFlowConfig::ResolveEnding(int32 CompletedKeyQuests, int32 TotalKeyQuests, FMiniEndingResult& OutResult) const
{
	if (CompletedKeyQuests >= 0 && CompletedKeyQuests <= TotalKeyQuests && TotalKeyQuests <= MaxKeyQuestCount
		&& HasValidDefinitions())
	{
		for (const FMiniEndingTierConfig& Tier : EndingTiers)
		{
			if (CompletedKeyQuests >= Tier.MinCompletedKeyQuests && CompletedKeyQuests <= Tier.MaxCompletedKeyQuests)
			{
				OutResult = {Tier.EndingTag, Tier.Title, Tier.Description, CompletedKeyQuests, TotalKeyQuests};
				return true;
			}
		}
	}

	UE_LOG(LogMiniFlow, Error, TEXT("Cannot resolve ending for %d/%d key quests with %s."),
		CompletedKeyQuests, TotalKeyQuests, *GetName());
	return false;
}

bool UMiniFlowConfig::HasValidDefinitions() const
{
	TArray<FText> Errors;
	CollectDefinitionErrors(Errors);
	return Errors.IsEmpty();
}

void UMiniFlowConfig::CollectDefinitionErrors(TArray<FText>& OutErrors) const
{
	for (const float Duration : {TransitionTiming.FadeOutDuration, TransitionTiming.BlackHoldDuration, TransitionTiming.FadeInDuration})
	{
		if (!FMath::IsFinite(Duration) || Duration < 0.0f)
		{
			OutErrors.Add(NSLOCTEXT("MiniFlow", "InvalidDuration", "Transition durations must be finite and non-negative."));
			break;
		}
	}

	const FGameplayTag EndingRoot = MiniGameplayTags::Ending_DimGlow.GetTag().RequestDirectParent();
	TSet<FGameplayTag> EndingTags;
	int32 Coverage[MaxKeyQuestCount + 1] = {};
	for (const FMiniEndingTierConfig& Tier : EndingTiers)
	{
		if (!Tier.EndingTag.IsValid() || Tier.EndingTag == EndingRoot || !Tier.EndingTag.MatchesTag(EndingRoot)
			|| EndingTags.Contains(Tier.EndingTag))
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniFlow", "InvalidEndingTag", "Invalid or duplicate ending tag: {0}."),
				FText::FromString(Tier.EndingTag.ToString())));
		}
		EndingTags.Add(Tier.EndingTag);

		if (Tier.MinCompletedKeyQuests < 0 || Tier.MinCompletedKeyQuests > Tier.MaxCompletedKeyQuests
			|| Tier.MaxCompletedKeyQuests > MaxKeyQuestCount)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniFlow", "InvalidEndingRange", "Ending {0} must have an ordered range within 0 to 3."),
				FText::FromString(Tier.EndingTag.ToString())));
			continue;
		}

		for (int32 Count = Tier.MinCompletedKeyQuests; Count <= Tier.MaxCompletedKeyQuests; ++Count)
		{
			++Coverage[Count];
		}
	}

	if (EndingTiers.Num() != 3)
	{
		OutErrors.Add(NSLOCTEXT("MiniFlow", "InvalidTierCount", "Configure exactly three ending tiers."));
	}

	for (int32 Count = 0; Count <= MaxKeyQuestCount; ++Count)
	{
		if (Coverage[Count] != 1)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MiniFlow", "InvalidEndingCoverage",
				"Completed key quest count {0} must match exactly one ending tier."), FText::AsNumber(Count)));
		}
	}
}

#if WITH_EDITOR
EDataValidationResult UMiniFlowConfig::IsDataValid(FDataValidationContext& Context) const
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
