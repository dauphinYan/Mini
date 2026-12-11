#include "Gameplay/MiniHudTypes.h"
#include "Data/MiniGameplayTags.h"
#include "Data/Time/MiniTimeTypes.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"

#define LOCTEXT_NAMESPACE "MiniHud"

FMiniHudTimeView MiniHud::BuildTimeView(const FMiniTimeSnapshot& Snapshot)
{
	using namespace MiniGameplayTags;

	FMiniHudTimeView View;
	View.Day = Snapshot.Day;
	View.Hour = Snapshot.Hour;
	View.PeriodTag = Snapshot.PeriodTag;
	View.WeatherTag = Snapshot.WeatherTag;
	View.DayText = FText::Format(LOCTEXT("Day", "第 {0} 天"), FText::AsNumber(View.Day));
	View.TimeText = FText::FromString(FString::Printf(TEXT("%02d:00"), View.Hour));

	if (View.PeriodTag == Time_Period_Morning)
	{
		View.PeriodText = LOCTEXT("Morning", "清晨");
	}
	else if (View.PeriodTag == Time_Period_Afternoon)
	{
		View.PeriodText = LOCTEXT("Afternoon", "午后");
	}
	else if (View.PeriodTag == Time_Period_Night)
	{
		View.PeriodText = LOCTEXT("Night", "夜晚");
	}

	if (View.WeatherTag == Time_Weather_Sunny)
	{
		View.WeatherText = LOCTEXT("Sunny", "晴");
	}
	else if (View.WeatherTag == Time_Weather_Rainy)
	{
		View.WeatherText = LOCTEXT("Rain", "雨");
	}
	else if (View.WeatherTag == Time_Weather_Cloudy)
	{
		View.WeatherText = LOCTEXT("Cloudy", "阴");
	}
	else if (View.WeatherTag == Time_Weather_FestivalNight)
	{
		View.WeatherText = LOCTEXT("FestivalNight", "祭典夜");
	}

	View.CombinedClockText = FText::Format(LOCTEXT("Clock", "{0}  {1}  {2}  {3}"),
		View.DayText, View.PeriodText, View.TimeText, View.WeatherText);
	return View;
}

FMiniHudQuestView MiniHud::BuildQuestView(const UMiniQuestSubsystem& Quest)
{
	FMiniHudQuestView View;
	View.CompletedKeyQuestCount = Quest.GetCompletedKeyQuestCount();
	View.TotalKeyQuestCount = Quest.GetTotalKeyQuestCount();

	TArray<FGameplayTag> Tags;
	Quest.GetAllQuestTags(Tags);
	for (const FGameplayTag& Tag : Tags)
	{
		if (Quest.GetQuestState(Tag) == EMiniQuestState::Accepted)
		{
			const FMiniQuestDefinition& Definition = *Quest.GetQuestDefinition(Tag);
			View.ActiveQuests.Add({Tag, Definition.DisplayName, Definition.Category});
		}
	}

	View.ActiveQuests.StableSort([](const FMiniHudQuestEntry& A, const FMiniHudQuestEntry& B)
	{
		return A.Category == EMiniQuestCategory::KeyPreparation && B.Category != EMiniQuestCategory::KeyPreparation;
	});
	return View;
}

#undef LOCTEXT_NAMESPACE
