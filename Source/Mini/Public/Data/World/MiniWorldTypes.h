#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MiniWorldTypes.generated.h"

MINI_API DECLARE_LOG_CATEGORY_EXTERN(LogMiniWorld, Log, All);

UENUM()
enum class EMiniWorldRulePriority : uint8
{
	DefaultRoutine = 0,
	WeatherOverride = 1,
	CausalOverride = 2
};

enum class EMiniWorldRefreshReason : uint8
{
	InitialSync,
	FlowTransition,
	DebugRefresh,
	Reset
};

USTRUCT()
struct FMiniWorldCondition
{
	GENERATED_BODY()

	// 最早生效日
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin = "0"))
	int32 MinDay = 0;

	// 最晚生效日
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin = "0"))
	int32 MaxDay = 0;

	// 时段任一
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Time.Period"))
	FGameplayTagContainer RequiredPeriodTags;

	// 天气任一
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Time.Weather"))
	FGameplayTagContainer RequiredWeatherTags;

	// 因果须齐全
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Causal"))
	FGameplayTagContainer RequiredCausalTags;

	// 互斥因果
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Causal"))
	FGameplayTagContainer BlockedCausalTags;
};

USTRUCT()
struct FMiniWorldObjectCondition : public FMiniWorldCondition
{
	GENERATED_BODY()

	// 须在场角色
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "NPC"))
	FGameplayTag RequiredPresentNpcTag;

	// 角色所在区域
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Location"))
	FGameplayTag RequiredNpcAreaTag;
};

USTRUCT()
struct FMiniEnvironmentSlotRule
{
	GENERATED_BODY()

	// 环境生效日
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin = "1"))
	int32 Day = 1;

	// 环境生效时段
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Time.Period"))
	FGameplayTag PeriodTag;

	// 环境预设标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Env.Preset"))
	FGameplayTag PresetTag;

	// 启用降雨粒子
	UPROPERTY(EditAnywhere, Category = "World")
	bool bEnableRainFx = false;

	// 启用祭典粒子
	UPROPERTY(EditAnywhere, Category = "World")
	bool bEnableFestivalFx = false;
};

USTRUCT()
struct FMiniEnvironmentPresetParams
{
	GENERATED_BODY()

	// 环境预设标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Env.Preset"))
	FGameplayTag PresetTag;

	// 主光旋转
	UPROPERTY(EditAnywhere, Category = "World")
	FRotator SunRotation = FRotator(-45.0, 0.0, 0.0);

	// 主光强度
	UPROPERTY(EditAnywhere, Category = "World")
	float SunIntensity = 5.0f;

	// 主光颜色
	UPROPERTY(EditAnywhere, Category = "World")
	FLinearColor SunLightColor = FLinearColor::White;

	// 天光强度
	UPROPERTY(EditAnywhere, Category = "World")
	float SkyLightIntensity = 1.0f;

	// 天光颜色
	UPROPERTY(EditAnywhere, Category = "World")
	FLinearColor SkyLightColor = FLinearColor::White;

	// 高度雾密度
	UPROPERTY(EditAnywhere, Category = "World")
	float FogDensity = 0.02f;

	// 雾散射颜色
	UPROPERTY(EditAnywhere, Category = "World")
	FLinearColor FogInscatteringColor = FLinearColor::White;

	// 曝光补偿
	UPROPERTY(EditAnywhere, Category = "World")
	float ExposureBias = 0.0f;
};

USTRUCT()
struct FMiniNpcScheduleRule
{
	GENERATED_BODY()

	// 覆写优先级
	UPROPERTY(EditAnywhere, Category = "World")
	EMiniWorldRulePriority Priority = EMiniWorldRulePriority::DefaultRoutine;

	// 规则生效条件
	UPROPERTY(EditAnywhere, Category = "World")
	FMiniWorldCondition Condition;

	// 角色是否在场
	UPROPERTY(EditAnywhere, Category = "World")
	bool bIsPresent = true;

	// 角色落位锚点
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "Location"))
	FGameplayTag AnchorLocationTag;

	// 角色状态标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "NpcState"))
	FGameplayTag NpcStateTag;

	// 角色状态文字
	UPROPERTY(EditAnywhere, Category = "World")
	FText StatusLabel;
};

USTRUCT()
struct FMiniNpcScheduleDefinition
{
	GENERATED_BODY()

	// 角色标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "NPC"))
	FGameplayTag NpcTag;

	// 角色显示名
	UPROPERTY(EditAnywhere, Category = "World")
	FText DisplayName;

	// 日程覆写规则
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniNpcScheduleRule> Rules;
};

USTRUCT()
struct FMiniWorldObjectStateRule
{
	GENERATED_BODY()

	// 覆写优先级
	UPROPERTY(EditAnywhere, Category = "World")
	EMiniWorldRulePriority Priority = EMiniWorldRulePriority::DefaultRoutine;

	// 规则生效条件
	UPROPERTY(EditAnywhere, Category = "World")
	FMiniWorldObjectCondition Condition;

	// 物件是否显示
	UPROPERTY(EditAnywhere, Category = "World")
	bool bVisible = true;

	// 物件是否点亮
	UPROPERTY(EditAnywhere, Category = "World")
	bool bLit = false;

	// 是否启动粒子
	UPROPERTY(EditAnywhere, Category = "World")
	bool bFxActive = false;
};

USTRUCT()
struct FMiniWorldObjectDefinition
{
	GENERATED_BODY()

	// 物件标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "WorldObject"))
	FGameplayTag ObjectTag;

	// 默认显隐
	UPROPERTY(EditAnywhere, Category = "World")
	bool DefaultVisible = true;

	// 默认亮灭
	UPROPERTY(EditAnywhere, Category = "World")
	bool DefaultLit = false;

	// 默认粒子状态
	UPROPERTY(EditAnywhere, Category = "World")
	bool DefaultFxActive = false;

	// 物件覆写规则
	UPROPERTY(EditAnywhere, Category = "World")
	TArray<FMiniWorldObjectStateRule> Rules;
};

struct FMiniWorldEvalContext
{
	int32 Day = 1;

	FGameplayTag PeriodTag;

	FGameplayTag WeatherTag;

	FGameplayTagContainer ActiveCausalTags;
};

struct FMiniEnvironmentResolvedState
{
	FGameplayTag PresetTag;

	bool bEnableRainFx = false;

	bool bEnableFestivalFx = false;
};

struct FMiniNpcResolvedState
{
	FGameplayTag NpcTag;

	bool bIsPresent = false;

	FGameplayTag AnchorLocationTag;

	FGameplayTag NpcStateTag;

	FText StatusLabel;

	EMiniWorldRulePriority MatchedPriority = EMiniWorldRulePriority::DefaultRoutine;
};

struct FMiniWorldObjectResolvedState
{
	FGameplayTag ObjectTag;

	bool bVisible = true;

	bool bLit = false;

	bool bFxActive = false;

	EMiniWorldRulePriority MatchedPriority = EMiniWorldRulePriority::DefaultRoutine;
};

struct FMiniWorldPresentationSnapshot
{
	FMiniWorldEvalContext Context;

	FMiniEnvironmentResolvedState EnvironmentState;

	TMap<FGameplayTag, FMiniNpcResolvedState> NpcStates;

	TMap<FGameplayTag, FMiniWorldObjectResolvedState> ObjectStates;
};

struct FMiniWorldRefreshEvent
{
	EMiniWorldRefreshReason Reason = EMiniWorldRefreshReason::FlowTransition;

	FMiniWorldPresentationSnapshot Snapshot;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniWorldPresentationRefreshed, const FMiniWorldRefreshEvent&);
