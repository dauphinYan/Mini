#pragma once

#include "Engine/DataAsset.h"
#include "MiniTimeTypes.h"
#include "MiniDailyScheduleConfig.generated.h"

UCLASS()
class MINI_API UMiniDailyScheduleConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	// 默认将最终日的夜晚设为锁定时段。
	UMiniDailyScheduleConfig();

#if WITH_EDITOR
	// 在编辑器中校验所有天数和时段的天气配置。
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

public:
	// 按天数与时段查询天气配置。
	bool FindWeather(int32 Day, const FGameplayTag& PeriodTag, FGameplayTag& OutWeatherTag) const;

	// 根据有序的时段起点解析小时所属时段。
	bool ResolvePeriodByHour(int32 Hour, FGameplayTag& OutPeriodTag) const;

	// 查询指定时段的起始小时。
	bool FindPeriodStartHour(const FGameplayTag& PeriodTag, int32& OutStartHour) const;

	// 获取每天的首个时段及起始小时。
	bool GetFirstPeriod(FGameplayTag& OutPeriodTag, int32& OutStartHour) const;

	// 获取同一天的下一个时段及起始小时。
	bool GetNextPeriodInDay(const FGameplayTag& CurrentPeriod, FGameplayTag& OutNextPeriodTag, int32& OutNextStartHour) const;

	// 校验天数范围、时段顺序与最终日锁定时段。
	bool HasValidPeriodDefinitions() const;

public:
	UPROPERTY(EditAnywhere, Category = "Schedule", meta = (ClampMin = "1"))
	int32 MinDay = 1;

	UPROPERTY(EditAnywhere, Category = "Schedule", meta = (ClampMin = "1"))
	int32 MaxDay = 4;

	UPROPERTY(EditAnywhere, Category = "Schedule", meta = (Categories = "Time.Period"))
	FGameplayTag FinalLockedPeriodTag;

	// 时段须按起始小时严格升序排列。
	UPROPERTY(EditAnywhere, Category = "Schedule")
	TArray<FMiniTimePeriodConfig> PeriodDefinitions;

	// 每个天数与时段组合对应唯一一条天气配置。
	UPROPERTY(EditAnywhere, Category = "Schedule")
	TArray<FMiniDaySlotConfig> DaySlots;
};
