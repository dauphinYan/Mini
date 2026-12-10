#pragma once

#include "Data/World/MiniWorldTypes.h"
#include "Engine/DataAsset.h"
#include "MiniWorldDirectorConfig.generated.h"

UCLASS()
class MINI_API UMiniWorldDirectorConfig : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 资产校验
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

public:
	// 查环境槽
	const FMiniEnvironmentSlotRule* FindEnvironmentSlot(int32 Day, const FGameplayTag& PeriodTag) const;

	// 查光照预设
	const FMiniEnvironmentPresetParams* FindEnvironmentPreset(const FGameplayTag& PresetTag) const;

	// 查角色日程
	const FMiniNpcScheduleDefinition* FindNpcSchedule(const FGameplayTag& NpcTag) const;

	// 查物件定义
	const FMiniWorldObjectDefinition* FindWorldObjectDefinition(const FGameplayTag& ObjectTag) const;

	// 校验定义
	bool HasValidDefinitions() const;

public:
	// 每日环境槽位
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniEnvironmentSlotRule> EnvironmentSlots;

	// 环境参数预设
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniEnvironmentPresetParams> EnvironmentPresets;

	// 角色日程定义
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniNpcScheduleDefinition> NpcSchedules;

	// 动态物件定义
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniWorldObjectDefinition> WorldObjects;

private:
	void CollectDefinitionErrors(TArray<FText>& OutErrors) const;
};
