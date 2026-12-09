#pragma once

#include "Engine/DeveloperSettings.h"
#include "MiniTimeSettings.generated.h"

class UMiniDailyScheduleConfig;

UCLASS(Config = Game, DefaultConfig)
class MINI_API UMiniTimeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 设置项目设置中 Game 分类下的页面名称。
	virtual FText GetSectionText() const override;
#endif

public:
	UPROPERTY(Config, EditAnywhere, Category = "Schedule")
	TSoftObjectPtr<UMiniDailyScheduleConfig> DailyScheduleConfig;
};
