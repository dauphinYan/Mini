#pragma once

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "MiniFlowPoint.generated.h"

class UMiniInteractableComponent;

UENUM(BlueprintType)
enum class EMiniFlowAction : uint8
{
	Rest,
	Festival,
	QuestObject,
	NoticeBoard
};

UCLASS()
class MINI_API AMiniFlowPoint : public AActor
{
	GENERATED_BODY()

public:
	AMiniFlowPoint();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void BeginPlay() override;

public:
	/** 查询交互提示 */
	FText GetInteractionPrompt() const;

	/** 打开物件对白 */
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void Interact() const;

	/** 判断交互距离 */
	bool IsInRange(const FVector& PlayerLocation) const;

private:
	void SyncInteractableComponent();

private:
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<USceneComponent> PointRoot;

	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UMiniInteractableComponent> InteractableComponent;

	/** 交互类型 */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	EMiniFlowAction Action = EMiniFlowAction::Rest;

	/** 任务物件 */
	UPROPERTY(EditInstanceOnly, Category = "Interaction", meta = (Categories = "Interactable"))
	FGameplayTag ObjectTag;

	/** 关联物件 */
	UPROPERTY(EditInstanceOnly, Category = "Interaction")
	TObjectPtr<AActor> TargetActor;

	/** 交互半径 */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractionRadius = 185.0f;
};
