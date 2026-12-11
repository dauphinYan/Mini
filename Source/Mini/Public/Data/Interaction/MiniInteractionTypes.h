#pragma once

#include "Data/Quest/MiniQuestTypes.h"
#include "Data/Time/MiniTimeTypes.h"
#include "Data/World/MiniWorldTypes.h"
#include "MiniInteractionTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMiniInteraction, Log, All);

UENUM()
enum class EMiniDialogueRulePriority : uint8
{
	Default,
	WeatherOverride,
	QuestOrCausalOverride,
	SpecificEvent
};

UENUM(BlueprintType)
enum class EMiniDialogueOptionAction : uint8
{
	Close,
	GoToEntry,
	AcceptQuest,
	ExecuteQuest,
	RestToNextPeriod,
	TriggerFestivalEnding
};

enum class EMiniDialogueCloseReason : uint8
{
	UserClosed,
	HandedOffToFlow,
	FlowReset,
	TransitionStarted,
	WorldRefreshed,
	TargetInvalidated
};

USTRUCT()
struct FMiniQuestStateRequirement
{
	GENERATED_BODY()

	/** 任务标签 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (Categories = "Quest"))
	FGameplayTag QuestTag;

	/** 允许状态 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<EMiniQuestState> AllowedStates;
};

USTRUCT()
struct FMiniDialogueCondition
{
	GENERATED_BODY()

	/** 世界条件 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FMiniWorldCondition WorldCondition;

	/** 任务条件 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<FMiniQuestStateRequirement> QuestRequirements;
};

USTRUCT()
struct FMiniDialogueOptionConfig
{
	GENERATED_BODY()

	/** 按钮文案 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FText Label;

	/** 选项动作 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	EMiniDialogueOptionAction ActionType = EMiniDialogueOptionAction::Close;

	/** 关联任务 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (Categories = "Quest"))
	FGameplayTag TargetQuestTag;

	/** 后续对白 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FName NextEntryId;

	/** 显示条件 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FMiniDialogueCondition Condition;
};

USTRUCT()
struct FMiniDialogueEntry
{
	GENERATED_BODY()

	/** 对白编号 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FName EntryId;

	/** 对话对象 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (Categories = "NPC,Interactable"))
	FGameplayTag TargetTag;

	/** 可作入口 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	bool bEntryPoint = true;

	/** 匹配优先级 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	EMiniDialogueRulePriority Priority = EMiniDialogueRulePriority::Default;

	/** 出现条件 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FMiniDialogueCondition Condition;

	/** 说话人覆盖 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FText SpeakerNameOverride;

	/** 对白正文 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (MultiLine = "true"))
	FText BodyText;

	/** 可选操作 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<FMiniDialogueOptionConfig> Options;

	/** 补齐动态选项 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	bool bAutoAppendDynamicOptions = true;
};

USTRUCT()
struct FMiniInteractableCategoryConfig
{
	GENERATED_BODY()

	/** 交互分类标签 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (Categories = "Interactable"))
	FGameplayTag InteractableTag;

	/** 默认交互提示模板 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FText PromptFormat;

	/** 默认兜底对白正文 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (MultiLine = "true"))
	FText DefaultObservationText;

	/** 绑定任务状态兜底对白 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TMap<EMiniQuestState, FText> QuestStateObservationTexts;
};

USTRUCT()
struct FMiniInteractableMetaConfig
{
	GENERATED_BODY()

	/** 对象标签 */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (Categories = "NPC,Interactable"))
	FGameplayTag TargetTag;

	/** 显示名称 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FText DisplayName;

	/** 提示模板 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FText InteractPromptFormat;
};

struct FMiniDialogueEvalContext
{
	FMiniWorldEvalContext WorldContext;

	TMap<FGameplayTag, EMiniQuestState> QuestStates;

	TArray<FGameplayTag> AcceptableQuestTags;

	FGameplayTag BoundObjectQuestTag;

	bool bCanCompleteBoundQuest = false;

	TMap<FGameplayTag, FMiniQuestDefinition> QuestDefinitions;

	FMiniRestPreview RestPreview;

	bool bIsFinalFestivalNight = false;

	FText DisplayNameOverride;
};

USTRUCT(BlueprintType)
struct FMiniDialogueResolvedOption
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	int32 OptionIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText DisplayText;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	EMiniDialogueOptionAction ActionType = EMiniDialogueOptionAction::Close;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FGameplayTag TargetQuestTag;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName NextEntryId;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	int32 CostHours = 0;

	/** 独立徽标使用的无耗时文案 */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText LabelWithoutCost;
};

struct FMiniActiveDialogueView
{
	FGameplayTag TargetTag;

	FName EntryId;

	FText SpeakerName;

	FText BodyText;

	TArray<FMiniDialogueResolvedOption> Options;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueOpened, const FMiniActiveDialogueView&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueUpdated, const FMiniActiveDialogueView&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueClosed, EMiniDialogueCloseReason);
