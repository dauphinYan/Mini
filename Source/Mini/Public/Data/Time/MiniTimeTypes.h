#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MiniTimeTypes.generated.h"

MINI_API DECLARE_LOG_CATEGORY_EXTERN(LogMiniTime, Log, All);

enum class EMiniTimeChangeReason : uint8
{
	Advance,
	Rest,
	DebugJump,
	Reset,
	LoadSave
};

USTRUCT()
struct FMiniTimePeriodConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Time", meta = (Categories = "Time.Period"))
	FGameplayTag PeriodTag;

	UPROPERTY(EditAnywhere, Category = "Time", meta = (ClampMin = "0", ClampMax = "23"))
	int32 StartHour = 0;
};

USTRUCT()
struct FMiniDaySlotConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Time", meta = (ClampMin = "1"))
	int32 Day = 1;

	UPROPERTY(EditAnywhere, Category = "Time", meta = (Categories = "Time.Period"))
	FGameplayTag PeriodTag;

	UPROPERTY(EditAnywhere, Category = "Time", meta = (Categories = "Time.Weather"))
	FGameplayTag WeatherTag;
};

struct FMiniTimeSnapshot
{
	int32 Day = 1;

	int32 Hour = 6;

	FGameplayTag PeriodTag;

	FGameplayTag WeatherTag;
};

struct FMiniTimeChangeEvent
{
	FMiniTimeSnapshot PreviousTime;

	FMiniTimeSnapshot CurrentTime;

	EMiniTimeChangeReason Reason = EMiniTimeChangeReason::Advance;

	bool bDayChanged = false;

	bool bPeriodChanged = false;

	bool bHourChanged = false;

	bool bWeatherChanged = false;

	bool bClampedByFinalNight = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniTimeChanged, const FMiniTimeChangeEvent&);

struct FMiniRestPreview
{
	bool bCanRest = false;

	int32 CostHours = 0;

	int32 TargetDay = 1;

	int32 TargetHour = 6;

	FGameplayTag TargetPeriodTag;
};

USTRUCT()
struct FMiniTimeSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	int32 Day = 1;

	UPROPERTY(SaveGame)
	int32 Hour = 6;
};
