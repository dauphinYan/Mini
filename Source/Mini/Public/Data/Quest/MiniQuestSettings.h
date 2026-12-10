#pragma once

#include "Engine/DeveloperSettings.h"
#include "MiniQuestSettings.generated.h"

class UMiniQuestConfig;

UCLASS(Config = Game, DefaultConfig)
class MINI_API UMiniQuestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 指定项目设置的页面名称
	virtual FText GetSectionText() const override;
#endif

public:
	UPROPERTY(Config, EditAnywhere, Category = "Quest")
	TSoftObjectPtr<UMiniQuestConfig> QuestConfig;
};
