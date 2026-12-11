#pragma once

#include "Components/WidgetComponent.h"
#include "TimerManager.h"
#include "MiniNpcNameplateComponent.generated.h"

struct FMiniActiveDialogueView;
struct FMiniNpcResolvedState;
enum class EMiniDialogueCloseReason : uint8;
enum class EMiniFlowState : uint8;
class UMiniNpcScheduleComponent;

UCLASS(ClassGroup = (Mini), meta = (BlueprintSpawnableComponent))
class MINI_API UMiniNpcNameplateComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UMiniNpcNameplateComponent();

public:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RefreshVisibility();

	void HandleScheduleApplied(const FMiniNpcResolvedState& State);

	void HandleFlowChanged(EMiniFlowState OldState, EMiniFlowState NewState);

	void HandleDialogueOpened(const FMiniActiveDialogueView& View);

	void HandleDialogueClosed(EMiniDialogueCloseReason Reason);

	FText ResolveDisplayName() const;

private:
	/** 角色强调色 */
	UPROPERTY(EditAnywhere, Category = "Nameplate")
	FLinearColor AccentColor = FLinearColor(0.95f, 0.78f, 0.42f, 1.0f);

	/** 可见距离上限 */
	UPROPERTY(EditAnywhere, Category = "Nameplate", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxVisibleDistance = 1200.0f;

	/** 对话期间隐藏 */
	UPROPERTY(EditAnywhere, Category = "Nameplate")
	bool bHideDuringDialogue = true;

	TWeakObjectPtr<UMiniNpcScheduleComponent> Schedule;

	FTimerHandle VisibilityTimer;
};
