#pragma once

#include "Data/Interaction/MiniInteractionTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "MiniInteractionSubsystem.generated.h"

class UMiniDialogueConfig;
class UMiniInteractableComponent;
struct FMiniTransitionPhaseEvent;

UCLASS()
class MINI_API UMiniInteractionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	virtual void Deinitialize() override;

public:
	/** 注册关卡交互组件 */
	void RegisterInteractable(UMiniInteractableComponent* Component);

	/** 注销关卡交互组件 */
	void UnregisterInteractable(UMiniInteractableComponent* Component);

	/** 查找最近可用目标 */
	UMiniInteractableComponent* FindBestInteractable(const FVector& PlayerLocation, FText& OutPrompt) const;

	/** 检查目标交互条件 */
	bool CanInteractWith(const UMiniInteractableComponent& Component, FText* OutPrompt = nullptr) const;

	/** 打开附近目标对白 */
	bool TryBeginInteraction(UMiniInteractableComponent* TargetComponent);

	/** 按标签打开已注册目标 */
	bool TryBeginInteractionByTag(const FGameplayTag& InteractableTypeTag, const FGameplayTag& TargetTag);

	/** 提交当前选项 */
	bool SelectOption(int32 OptionIndex);

	/** 关闭当前对白 */
	void CloseDialogue(EMiniDialogueCloseReason Reason = EMiniDialogueCloseReason::UserClosed);

public:
	/** 检查对白是否开启 */
	bool IsDialogueActive() const { return bDialogueActive; }

	/** 读取当前对白视图 */
	bool GetActiveDialogueView(FMiniActiveDialogueView& OutView) const;

	/** 检查配置可用性 */
	bool HasValidConfig() const { return DialogueConfig != nullptr; }

	/** 读取只读对白配置 */
	const UMiniDialogueConfig* GetDialogueConfig() const { return DialogueConfig; }

public:
	FOnMiniDialogueOpened OnDialogueOpened;

	FOnMiniDialogueUpdated OnDialogueUpdated;

	FOnMiniDialogueClosed OnDialogueClosed;

private:
	bool OpenDialogue(UMiniInteractableComponent& Target);

	bool BuildEvalContext(const UMiniInteractableComponent& Target, FMiniDialogueEvalContext& OutContext) const;

	bool UpdateEntry(FName EntryId);

	void HandleFlowResetRequested();

	void HandleTransitionPhaseChanged(const FMiniTransitionPhaseEvent& Event);

	void HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UMiniDialogueConfig> DialogueConfig;

	TArray<TWeakObjectPtr<UMiniInteractableComponent>> RegisteredInteractables;

	bool bDialogueActive = false;

	TWeakObjectPtr<UMiniInteractableComponent> ActiveTargetComponent;

	FMiniActiveDialogueView ActiveDialogueView;

	FDelegateHandle FlowResetHandle;

	FDelegateHandle TransitionPhaseHandle;

	FDelegateHandle WorldRefreshedHandle;
};
