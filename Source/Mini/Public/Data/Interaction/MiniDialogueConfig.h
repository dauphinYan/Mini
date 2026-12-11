#pragma once

#include "Data/Interaction/MiniInteractionTypes.h"
#include "Engine/DataAsset.h"
#include "MiniDialogueConfig.generated.h"

UCLASS()
class MINI_API UMiniDialogueConfig : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	/** 校验对白配置 */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

public:
	/** 查找分类提示模板 */
	const FText* FindPromptFormatForTag(const FGameplayTag& InteractableTypeTag) const;

	/** 查找分类兜底对白 */
	const FText* FindObservationTextForTag(const FGameplayTag& InteractableTypeTag,
		const EMiniQuestState* BoundQuestState = nullptr) const;

	/** 查找对象元数据 */
	const FMiniInteractableMetaConfig* FindInteractableMeta(const FGameplayTag& TargetTag) const;

	/** 查找指定对白 */
	const FMiniDialogueEntry* FindEntryById(FName EntryId) const;

	/** 收集对象对白入口 */
	void CollectEntryPointsForTarget(const FGameplayTag& TargetTag, TArray<const FMiniDialogueEntry*>& OutEntries) const;

	/** 检查配置可用性 */
	bool HasValidDefinitions() const;

public:
	/** 分类配置表 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<FMiniInteractableCategoryConfig> InteractableCategoryConfigs;

	/** 交互对象表 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<FMiniInteractableMetaConfig> InteractableMetas;

	/** 分支对白表 */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TArray<FMiniDialogueEntry> DialogueEntries;
};
