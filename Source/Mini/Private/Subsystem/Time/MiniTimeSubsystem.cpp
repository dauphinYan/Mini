#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Data/Time/MiniTimeSettings.h"

DEFINE_LOG_CATEGORY(LogMiniTime);

namespace
{
	constexpr int32 HoursPerDay = 24;
}

void UMiniTimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const TSoftObjectPtr<UMiniDailyScheduleConfig>& ConfigAsset = GetDefault<UMiniTimeSettings>()->DailyScheduleConfig;
	ScheduleConfig = ConfigAsset.LoadSynchronous();
	if (!ScheduleConfig)
	{
		UE_LOG(LogMiniTime, Error, TEXT("Failed to load the daily schedule config: %s"), *ConfigAsset.ToString());
		ensureAlwaysMsgf(false, TEXT("Bind a valid Daily Schedule Config in Mini Time Settings."));
		return;
	}

	ResetTime();
}

void UMiniTimeSubsystem::Deinitialize()
{
	OnTimeChanged.Clear();
	ScheduleConfig = nullptr;

	const FMiniTimeSnapshot InitialTime;
	CurrentDay = InitialTime.Day;
	CurrentHour = InitialTime.Hour;
	CurrentPeriodTag = InitialTime.PeriodTag;
	CurrentWeatherTag = InitialTime.WeatherTag;

	Super::Deinitialize();
}

bool UMiniTimeSubsystem::AdvanceHours(int32 DeltaHours, EMiniTimeChangeReason Reason)
{
	if (!EnsureConfigValid(TEXT("AdvanceHours")) || DeltaHours <= 0 || !CurrentPeriodTag.IsValid())
	{
		return false;
	}

	const int64 CandidateHour = int64(CurrentHour) + DeltaHours;
	if (CandidateHour < HoursPerDay)
	{
		return ApplyTimeState(CurrentDay, int32(CandidateHour), Reason, false, false);
	}

	if (CurrentDay == ScheduleConfig->MaxDay)
	{
		return ApplyTimeState(CurrentDay, HoursPerDay - 1, Reason, true, false);
	}

	return ApplyTimeState(CurrentDay + 1, ScheduleConfig->PeriodDefinitions[0].StartHour, Reason, false, false);
}

bool UMiniTimeSubsystem::RestToNextPeriod()
{
	const FMiniRestPreview Preview = CalculateRestPreview();
	return Preview.bCanRest && ApplyTimeState(Preview.TargetDay, Preview.TargetHour, EMiniTimeChangeReason::Rest, false, false);
}

bool UMiniTimeSubsystem::JumpToTime(int32 TargetDay, int32 TargetHour)
{
	if (!EnsureConfigValid(TEXT("JumpToTime")))
	{
		return false;
	}

	const int32 Day = FMath::Clamp(TargetDay, ScheduleConfig->MinDay, ScheduleConfig->MaxDay);
	const int32 Hour = FMath::Clamp(TargetHour, ScheduleConfig->PeriodDefinitions[0].StartHour, HoursPerDay - 1);
	return ApplyTimeState(Day, Hour, EMiniTimeChangeReason::DebugJump, false, true);
}

bool UMiniTimeSubsystem::JumpToPeriod(int32 TargetDay, const FGameplayTag& TargetPeriodTag)
{
	if (!EnsureConfigValid(TEXT("JumpToPeriod")))
	{
		return false;
	}

	int32 TargetHour;
	if (!ScheduleConfig->FindPeriodStartHour(TargetPeriodTag, TargetHour))
	{
		UE_LOG(LogMiniTime, Error, TEXT("JumpToPeriod: period %s is not defined in %s."),
			*TargetPeriodTag.ToString(), *GetNameSafe(ScheduleConfig.Get()));
		return false;
	}

	return JumpToTime(TargetDay, TargetHour);
}

bool UMiniTimeSubsystem::ResetTime()
{
	if (!EnsureConfigValid(TEXT("ResetTime")))
	{
		return false;
	}

	return ApplyTimeState(ScheduleConfig->MinDay, ScheduleConfig->PeriodDefinitions[0].StartHour,
		EMiniTimeChangeReason::Reset, false, true);
}

FMiniTimeSaveData UMiniTimeSubsystem::ExportSaveData() const
{
	FMiniTimeSaveData SaveData;
	SaveData.Day = CurrentDay;
	SaveData.Hour = CurrentHour;
	return SaveData;
}

bool UMiniTimeSubsystem::ImportSaveData(const FMiniTimeSaveData& SaveData)
{
	if (!EnsureConfigValid(TEXT("ImportSaveData")))
	{
		return false;
	}

	if (SaveData.Day < ScheduleConfig->MinDay || SaveData.Day > ScheduleConfig->MaxDay
		|| SaveData.Hour < ScheduleConfig->PeriodDefinitions[0].StartHour || SaveData.Hour >= HoursPerDay)
	{
		UE_LOG(LogMiniTime, Error, TEXT("ImportSaveData: day %d, hour %d is outside the configured time range."),
			SaveData.Day, SaveData.Hour);
		return false;
	}

	return ApplyTimeState(SaveData.Day, SaveData.Hour, EMiniTimeChangeReason::LoadSave, false, true);
}

FMiniTimeSnapshot UMiniTimeSubsystem::GetCurrentTimeSnapshot() const
{
	return {CurrentDay, CurrentHour, CurrentPeriodTag, CurrentWeatherTag};
}

FMiniRestPreview UMiniTimeSubsystem::CalculateRestPreview() const
{
	const FMiniRestPreview DisabledPreview{false, 0, CurrentDay, CurrentHour, CurrentPeriodTag};
	if (!EnsureConfigValid(TEXT("CalculateRestPreview")) || !CurrentPeriodTag.IsValid() || IsFinalFestivalNight())
	{
		return DisabledPreview;
	}

	int32 TargetDay = CurrentDay;
	int32 TargetHour;
	FGameplayTag TargetPeriod;
	if (!ScheduleConfig->GetNextPeriodInDay(CurrentPeriodTag, TargetPeriod, TargetHour))
	{
		if (CurrentDay == ScheduleConfig->MaxDay)
		{
			return DisabledPreview;
		}

		++TargetDay;
		ScheduleConfig->GetFirstPeriod(TargetPeriod, TargetHour);
	}

	if (!GetWeatherForSlot(TargetDay, TargetPeriod).IsValid())
	{
		return DisabledPreview;
	}

	const int32 CostHours = (TargetDay - CurrentDay) * HoursPerDay + TargetHour - CurrentHour;
	return {true, CostHours, TargetDay, TargetHour, TargetPeriod};
}

bool UMiniTimeSubsystem::IsFinalFestivalNight() const
{
	return ScheduleConfig && CurrentDay == ScheduleConfig->MaxDay
		&& CurrentPeriodTag.MatchesTagExact(ScheduleConfig->FinalLockedPeriodTag);
}

bool UMiniTimeSubsystem::HasValidConfig() const
{
	return ScheduleConfig && ScheduleConfig->HasValidPeriodDefinitions();
}

FGameplayTag UMiniTimeSubsystem::GetWeatherForSlot(int32 Day, const FGameplayTag& PeriodTag) const
{
	if (!EnsureConfigValid(TEXT("GetWeatherForSlot")))
	{
		return {};
	}

	FGameplayTag WeatherTag;
	if (!ScheduleConfig->FindWeather(Day, PeriodTag, WeatherTag))
	{
		UE_LOG(LogMiniTime, Error, TEXT("No unique, valid weather in %s for day %d, period %s."),
			*GetNameSafe(ScheduleConfig.Get()), Day, *PeriodTag.ToString());
		ensureMsgf(false, TEXT("Configure one valid weather entry for day %d, period %s."), Day, *PeriodTag.ToString());
		return {};
	}

	return WeatherTag;
}

bool UMiniTimeSubsystem::GetPeriodStartHour(const FGameplayTag& PeriodTag, int32& OutStartHour) const
{
	return EnsureConfigValid(TEXT("GetPeriodStartHour")) && ScheduleConfig->FindPeriodStartHour(PeriodTag, OutStartHour);
}

bool UMiniTimeSubsystem::EnsureConfigValid(const TCHAR* ContextName) const
{
	if (HasValidConfig())
	{
		return true;
	}

	UE_LOG(LogMiniTime, Error, TEXT("%s: schedule is missing or has invalid period definitions (%s)."),
		ContextName, *GetNameSafe(ScheduleConfig.Get()));
	ensureMsgf(false, TEXT("Bind and validate the Daily Schedule Config in Mini Time Settings."));
	return false;
}

bool UMiniTimeSubsystem::ApplyTimeState(int32 NewDay, int32 NewHour, EMiniTimeChangeReason Reason,
	bool bClampedByFinalNight, bool bForceBroadcast)
{
	FGameplayTag NewPeriod;
	if (!ScheduleConfig->ResolvePeriodByHour(NewHour, NewPeriod))
	{
		UE_LOG(LogMiniTime, Error, TEXT("Unable to resolve hour %d in %s."), NewHour, *GetNameSafe(ScheduleConfig.Get()));
		ensureMsgf(false, TEXT("No configured period covers hour %d."), NewHour);
		return false;
	}

	const FGameplayTag NewWeather = GetWeatherForSlot(NewDay, NewPeriod);
	if (!NewWeather.IsValid())
	{
		return false;
	}

	FMiniTimeChangeEvent Event;
	Event.PreviousTime = GetCurrentTimeSnapshot();
	Event.Reason = Reason;
	Event.bDayChanged = CurrentDay != NewDay;
	Event.bHourChanged = CurrentHour != NewHour;
	Event.bPeriodChanged = CurrentPeriodTag != NewPeriod;
	Event.bWeatherChanged = CurrentWeatherTag != NewWeather;
	Event.bClampedByFinalNight = bClampedByFinalNight;

	CurrentDay = NewDay;
	CurrentHour = NewHour;
	CurrentPeriodTag = NewPeriod;
	CurrentWeatherTag = NewWeather;

	Event.CurrentTime = GetCurrentTimeSnapshot();
	if (bForceBroadcast || Event.bDayChanged || Event.bHourChanged || Event.bPeriodChanged || Event.bWeatherChanged)
	{
		OnTimeChanged.Broadcast(Event);
	}

	return true;
}
