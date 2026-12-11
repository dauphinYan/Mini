#pragma once

#include "Components/ActorComponent.h"
#include "Data/Interaction/MiniInteractionTypes.h"
#include "MiniInteractableComponent.generated.h"

class UMiniDialogueConfig;

UCLASS(ClassGroup = (Mini), meta = (BlueprintSpawnableComponent))
class MINI_API UMiniInteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMiniInteractableComponent();

public:
	virtual void BeginPlay() override;

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

public:
	/** 检查目标是否在场 */
	bool IsTargetAvailable() const;

	/** 检查玩家交互距离 */
	bool IsInRange(const FVector& PlayerLocation) const;

public:
	/** 获取对象显示名称 */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FText GetDisplayName() const;

	/** 按配置获取对象名称 */
	FText GetDisplayName(const UMiniDialogueConfig* Config) const;

	/** 获取交互对象标签 */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	const FGameplayTag& GetTargetTag() const { return TargetTag; }

	/** 获取交互分类标签 */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	const FGameplayTag& GetInteractableTypeTag() const { return InteractableTypeTag; }

public:
	/** 交互分类标签 */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (Categories = "Interactable"))
	FGameplayTag InteractableTypeTag;

	/** 对象标签 */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (Categories = "NPC,Interactable"))
	FGameplayTag TargetTag;

	/** 显隐参考对象 */
	UPROPERTY(EditInstanceOnly, Category = "Interaction")
	TWeakObjectPtr<AActor> TargetActorOverride;

	/** 水平交互距离 */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractionRadius = 185.0f;

	/** 垂直交互距离 */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float MaxVerticalDistance = 180.0f;

	/** 自定义名称 */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	FText DisplayNameOverride;
};
