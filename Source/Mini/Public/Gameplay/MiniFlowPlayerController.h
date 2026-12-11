#pragma once

#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "MiniFlowPlayerController.generated.h"

class AMiniFlowPoint;
class UMiniFlowWidget;
struct FMiniEndingResult;
struct FMiniTransitionPhaseEvent;
struct FMiniWorldRefreshEvent;

UCLASS()
class MINI_API AMiniFlowPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	virtual void SetupInputComponent() override;

public:
	// 操作附近物件
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void Interact();

	// 从结局重开
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void RestartFromEnding();

private:
	void UpdatePrompt();

	AMiniFlowPoint* FindNearbyPoint(FText& OutPrompt) const;

	void HandleTransition(const FMiniTransitionPhaseEvent& Event);

	void HandleEndingPresented(const FMiniEndingResult& Result);

	void HandleEndingClosed();

	void HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event);

private:
	// 流程界面
	UPROPERTY(EditDefaultsOnly, Category = "Flow")
	TSubclassOf<UMiniFlowWidget> FlowWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UMiniFlowWidget> FlowWidget;

	FTimerHandle PromptTimer;
};
