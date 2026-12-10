#pragma once

#include "Engine/DeveloperSettings.h"
#include "MiniWorldDirectorSettings.generated.h"

class UMiniWorldDirectorConfig;

UCLASS(Config = Game, DefaultConfig)
class MINI_API UMiniWorldDirectorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 设置页名称
	virtual FText GetSectionText() const override;
#endif

public:
	// 调度配置资产
	UPROPERTY(Config, EditAnywhere, Category = "World")
	TSoftObjectPtr<UMiniWorldDirectorConfig> WorldDirectorConfig;
};
