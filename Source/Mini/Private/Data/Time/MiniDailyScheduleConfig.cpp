#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Data/MiniGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	bool IsScheduleTag(const FGameplayTag& Tag, const FGameplayTag& RootTag)
	{
		return Tag.IsValid() && Tag != RootTag && Tag.MatchesTag(RootTag);
	}
}

UMiniDailyScheduleConfig::UMiniDailyScheduleConfig()
	: FinalLockedPeriodTag(MiniGameplayTags::Time_Period_Night)
{
}

bool UMiniDailyScheduleConfig::FindWeather(int32 Day, const FGameplayTag& PeriodTag, FGameplayTag& OutWeatherTag) const
{
	int32 StartHour;
	if (Day < MinDay || Day > MaxDay || !FindPeriodStartHour(PeriodTag, StartHour))
	{
		return false;
	}

	const FMiniDaySlotConfig* MatchingSlot = nullptr;
	for (const FMiniDaySlotConfig& Slot : DaySlots)
	{
		if (Slot.Day == Day && Slot.PeriodTag == PeriodTag)
		{
			if (MatchingSlot)
			{
				return false;
			}

			MatchingSlot = &Slot;
		}
	}

	const FGameplayTag WeatherRoot = MiniGameplayTags::Time_Weather_Sunny.GetTag().RequestDirectParent();
	if (!MatchingSlot || !IsScheduleTag(MatchingSlot->WeatherTag, WeatherRoot))
	{
		return false;
	}

	OutWeatherTag = MatchingSlot->WeatherTag;
	return true;
}

bool UMiniDailyScheduleConfig::ResolvePeriodByHour(int32 Hour, FGameplayTag& OutPeriodTag) const
{
	if (Hour < 0 || Hour >= 24)
	{
		return false;
	}

	for (int32 Index = PeriodDefinitions.Num() - 1; Index >= 0; --Index)
	{
		const FMiniTimePeriodConfig& Period = PeriodDefinitions[Index];
		if (Hour >= Period.StartHour)
		{
			OutPeriodTag = Period.PeriodTag;
			return OutPeriodTag.IsValid();
		}
	}

	return false;
}

bool UMiniDailyScheduleConfig::FindPeriodStartHour(const FGameplayTag& PeriodTag, int32& OutStartHour) const
{
	const FMiniTimePeriodConfig* Period = PeriodDefinitions.FindByPredicate(
		[&PeriodTag](const FMiniTimePeriodConfig& Definition) { return Definition.PeriodTag == PeriodTag; });
	if (!Period)
	{
		return false;
	}

	OutStartHour = Period->StartHour;
	return true;
}

bool UMiniDailyScheduleConfig::GetFirstPeriod(FGameplayTag& OutPeriodTag, int32& OutStartHour) const
{
	if (PeriodDefinitions.IsEmpty())
	{
		return false;
	}

	const FMiniTimePeriodConfig& FirstPeriod = PeriodDefinitions[0];
	OutPeriodTag = FirstPeriod.PeriodTag;
	OutStartHour = FirstPeriod.StartHour;
	return true;
}

bool UMiniDailyScheduleConfig::GetNextPeriodInDay(const FGameplayTag& CurrentPeriod, FGameplayTag& OutNextPeriodTag, int32& OutNextStartHour) const
{
	const int32 Index = PeriodDefinitions.IndexOfByPredicate(
		[&CurrentPeriod](const FMiniTimePeriodConfig& Definition) { return Definition.PeriodTag == CurrentPeriod; });
	if (Index == INDEX_NONE || !PeriodDefinitions.IsValidIndex(Index + 1))
	{
		return false;
	}

	const FMiniTimePeriodConfig& NextPeriod = PeriodDefinitions[Index + 1];
	OutNextPeriodTag = NextPeriod.PeriodTag;
	OutNextStartHour = NextPeriod.StartHour;
	return true;
}

bool UMiniDailyScheduleConfig::HasValidPeriodDefinitions() const
{
	if (MinDay < 1 || MaxDay < MinDay || PeriodDefinitions.IsEmpty())
	{
		return false;
	}

	const FGameplayTag PeriodRoot = MiniGameplayTags::Time_Period_Morning.GetTag().RequestDirectParent();
	int32 PreviousStartHour = -1;
	FGameplayTagContainer PeriodTags;
	for (const FMiniTimePeriodConfig& Period : PeriodDefinitions)
	{
		if (Period.StartHour <= PreviousStartHour || Period.StartHour >= 24
			|| !IsScheduleTag(Period.PeriodTag, PeriodRoot) || PeriodTags.HasTagExact(Period.PeriodTag))
		{
			return false;
		}

		PeriodTags.AddTag(Period.PeriodTag);
		PreviousStartHour = Period.StartHour;
	}

	return PeriodTags.HasTagExact(FinalLockedPeriodTag);
}

#if WITH_EDITOR
EDataValidationResult UMiniDailyScheduleConfig::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult ParentResult = Super::IsDataValid(Context);
	if (!HasValidPeriodDefinitions())
	{
		Context.AddError(NSLOCTEXT("MiniTime", "InvalidPeriodDefinitions",
			"Set a valid day range and define unique Time.Period tags in strictly increasing hour order. The final locked period must be defined."));
		return EDataValidationResult::Invalid;
	}

	const FGameplayTag WeatherRoot = MiniGameplayTags::Time_Weather_Sunny.GetTag().RequestDirectParent();
	TMap<int32, TSet<FGameplayTag>> PeriodsByDay;
	int64 ValidSlotCount = 0;
	for (const FMiniDaySlotConfig& Slot : DaySlots)
	{
		int32 StartHour;
		if (Slot.Day < MinDay || Slot.Day > MaxDay || !FindPeriodStartHour(Slot.PeriodTag, StartHour)
			|| !IsScheduleTag(Slot.WeatherTag, WeatherRoot))
		{
			Context.AddError(FText::Format(NSLOCTEXT("MiniTime", "InvalidSlot",
				"Day {0}, period {1} has an invalid day, period or weather tag."),
				FText::AsNumber(Slot.Day), FText::FromString(Slot.PeriodTag.ToString())));
			continue;
		}

		TSet<FGameplayTag>& DayPeriods = PeriodsByDay.FindOrAdd(Slot.Day);
		bool bAlreadyConfigured = false;
		DayPeriods.Add(Slot.PeriodTag, &bAlreadyConfigured);
		if (bAlreadyConfigured)
		{
			Context.AddError(FText::Format(NSLOCTEXT("MiniTime", "DuplicateSlot",
				"Day {0}, period {1} has duplicate weather entries."),
				FText::AsNumber(Slot.Day), FText::FromString(Slot.PeriodTag.ToString())));
			continue;
		}

		++ValidSlotCount;
	}

	const int64 ExpectedSlotCount = (int64(MaxDay) - MinDay + 1) * PeriodDefinitions.Num();
	if (ValidSlotCount != ExpectedSlotCount)
	{
		Context.AddError(FText::Format(NSLOCTEXT("MiniTime", "IncompleteSchedule",
			"Expected {0} unique weather slots, but found {1} valid slots."),
			FText::AsNumber(ExpectedSlotCount), FText::AsNumber(ValidSlotCount)));
	}

	return ParentResult == EDataValidationResult::Invalid || Context.GetNumErrors() > 0
		? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif
