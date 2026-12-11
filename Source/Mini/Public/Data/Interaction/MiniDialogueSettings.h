#pragma once

#include "Engine/DeveloperSettings.h"
#include "MiniDialogueSettings.generated.h"

class UMiniDialogueConfig;

UCLASS(Config = Game, DefaultConfig)
class MINI_API UMiniDialogueSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	/** 设置页名称 */
	virtual FText GetSectionText() const override;
#endif

public:
	/** 默认对白资源 */
	UPROPERTY(Config, EditAnywhere, Category = "Dialogue")
	TSoftObjectPtr<UMiniDialogueConfig> DialogueConfig;
};
