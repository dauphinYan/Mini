#pragma once

#include "Engine/DeveloperSettings.h"
#include "MiniFlowSettings.generated.h"

class UMiniFlowConfig;

UCLASS(Config = Game, DefaultConfig)
class MINI_API UMiniFlowSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 设置页名称
	virtual FText GetSectionText() const override;
#endif

public:
	// 流程配置资产
	UPROPERTY(Config, EditAnywhere, Category = "Flow")
	TSoftObjectPtr<UMiniFlowConfig> FlowConfig;
};
