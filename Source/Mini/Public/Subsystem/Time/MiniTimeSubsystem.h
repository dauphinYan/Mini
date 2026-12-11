#pragma once

#include "Data/Time/MiniTimeTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MiniTimeSubsystem.generated.h"

class UMiniDailyScheduleConfig;

UCLASS()
class MINI_API UMiniTimeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 加载日程配置并解析初始时间。
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 清理日程引用、当前时间和事件绑定。
	virtual void Deinitialize() override;

public:
	// 推进正整数小时并应用跨天规则。
	bool AdvanceHours(int32 DeltaHours, EMiniTimeChangeReason Reason = EMiniTimeChangeReason::Advance);

	// 按当前休息预览推进时间。
	bool RestToNextPeriod();

	// 将目标天数和小时限制在合法范围后执行调试跳转。
	bool JumpToTime(int32 TargetDay, int32 TargetHour);

	// 调试跳转到指定时段的起点。
	bool JumpToPeriod(int32 TargetDay, const FGameplayTag& TargetPeriodTag);

	// 恢复至首日首个时段并广播重置事件。
	bool ResetTime();

public:
	// 导出用于存档的天数和小时。
	FMiniTimeSaveData ExportSaveData() const;

	// 恢复合法的天数和小时并重新派生时段与天气。
	bool ImportSaveData(const FMiniTimeSaveData& SaveData);

public:
	// 获取当前天数。
	int32 GetCurrentDay() const { return CurrentDay; }

	// 获取当前的整数小时。
	int32 GetCurrentHour() const { return CurrentHour; }

	// 获取当前时段。
	FGameplayTag GetCurrentPeriodTag() const { return CurrentPeriodTag; }

	// 获取当前日程槽位的天气。
	FGameplayTag GetCurrentWeatherTag() const { return CurrentWeatherTag; }

	// 获取包含时间和天气的完整快照。
	FMiniTimeSnapshot GetCurrentTimeSnapshot() const;

	// 计算可休息的目标时间与耗时。
	FMiniRestPreview CalculateRestPreview() const;

	// 判断当前是否处于最终日的锁定时段。
	bool IsFinalFestivalNight() const;

	// 检查日程是否加载且时段定义有效。
	bool HasValidConfig() const;

	// 获取只读日程配置。
	const UMiniDailyScheduleConfig* GetScheduleConfig() const { return ScheduleConfig.Get(); }

	// 查询指定天数与时段的天气。
	FGameplayTag GetWeatherForSlot(int32 Day, const FGameplayTag& PeriodTag) const;

	// 查询指定时段的起始小时
	bool GetPeriodStartHour(const FGameplayTag& PeriodTag, int32& OutStartHour) const;

public:
	FOnMiniTimeChanged OnTimeChanged;

private:
	bool EnsureConfigValid(const TCHAR* ContextName) const;

	bool ApplyTimeState(int32 NewDay, int32 NewHour, EMiniTimeChangeReason Reason, bool bClampedByFinalNight, bool bForceBroadcast);

private:
	int32 CurrentDay = 1;

	int32 CurrentHour = 6;

	FGameplayTag CurrentPeriodTag;

	FGameplayTag CurrentWeatherTag;

	UPROPERTY(Transient)
	TObjectPtr<const UMiniDailyScheduleConfig> ScheduleConfig;
};
