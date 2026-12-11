#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MiniFlowTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMiniFlow, Log, All);

enum class EMiniFlowState : uint8
{
	FreePlay,
	FadingOut,
	BlackHoldSettling,
	FadingIn,
	EndingScreen
};

enum class EMiniFlowRequestType : uint8
{
	None,
	ExecuteQuest,
	RestToNextPeriod,
	AdvanceHours,
	TriggerEnding,
	ResetGame
};

enum class EMiniTransitionPhase : uint8
{
	FadeOut,
	BlackHold,
	FadeIn,
	Finished
};

enum class EMiniInputLockReason : uint8
{
	None = 0,
	Transition = 1 << 0,
	EndingScreen = 1 << 1,
	Dialogue = 1 << 2
};
ENUM_CLASS_FLAGS(EMiniInputLockReason);

USTRUCT()
struct FMiniTransitionTimingConfig
{
	GENERATED_BODY()

	// 淡出秒数
	UPROPERTY(EditAnywhere, Category = "Transition", meta = (ClampMin = "0.0"))
	float FadeOutDuration = 0.35f;

	// 全黑秒数
	UPROPERTY(EditAnywhere, Category = "Transition", meta = (ClampMin = "0.0"))
	float BlackHoldDuration = 0.20f;

	// 淡入秒数
	UPROPERTY(EditAnywhere, Category = "Transition", meta = (ClampMin = "0.0"))
	float FadeInDuration = 0.35f;
};

USTRUCT()
struct FMiniEndingTierConfig
{
	GENERATED_BODY()

	// 结局标识
	UPROPERTY(EditAnywhere, Category = "Ending", meta = (Categories = "Ending"))
	FGameplayTag EndingTag;

	// 最少完成数
	UPROPERTY(EditAnywhere, Category = "Ending", meta = (ClampMin = "0"))
	int32 MinCompletedKeyQuests = 0;

	// 最多完成数
	UPROPERTY(EditAnywhere, Category = "Ending", meta = (ClampMin = "0"))
	int32 MaxCompletedKeyQuests = 1;

	// 结局名称
	UPROPERTY(EditAnywhere, Category = "Ending")
	FText Title;

	// 结局描述
	UPROPERTY(EditAnywhere, Category = "Ending", meta = (MultiLine = "true"))
	FText Description;
};

struct FMiniPendingFlowRequest
{
	EMiniFlowRequestType RequestType = EMiniFlowRequestType::None;

	FGameplayTag QuestTag;

	int32 DeltaHours = 0;

	bool bUseFadeTransition = true;

	bool bIgnoreFinalNightCheck = false;
};

struct FMiniTransitionPhaseEvent
{
	EMiniTransitionPhase Phase = EMiniTransitionPhase::Finished;

	EMiniFlowRequestType RequestType = EMiniFlowRequestType::None;

	float Duration = 0.0f;
};

USTRUCT(BlueprintType)
struct FMiniEndingResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ending")
	FGameplayTag EndingTag;

	UPROPERTY(BlueprintReadOnly, Category = "Ending")
	FText Title;

	UPROPERTY(BlueprintReadOnly, Category = "Ending")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Ending")
	int32 CompletedKeyQuestCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Ending")
	int32 TotalKeyQuestCount = 0;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMiniFlowStateChanged, EMiniFlowState, EMiniFlowState);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniTransitionPhaseChanged, const FMiniTransitionPhaseEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniEndingPresented, const FMiniEndingResult&);
DECLARE_MULTICAST_DELEGATE(FOnMiniEndingClosed);
DECLARE_MULTICAST_DELEGATE(FOnMiniFlowResetRequested);
