#pragma once

#include "Blueprint/UserWidget.h"
#include "MiniFlowWidget.generated.h"

struct FMiniEndingResult;
struct FMiniActiveDialogueView;
class UButton;
class UMiniDialogueWidget;
class UTextBlock;

UCLASS()
class MINI_API UMiniFlowWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

public:
	/** 更新时刻 */
	void SetClockText(const FText& Text);

	/** 更新交互提示 */
	void SetInteractionPrompt(const FText& Text);

	/** 显示结局 */
	void ShowEnding(const FMiniEndingResult& Result);

	/** 关闭结局 */
	void HideEnding();

	/** 显隐日程 */
	void SetClockVisible(bool bVisible);

	/** 显示当前对白 */
	void ShowDialogue(const FMiniActiveDialogueView& View);

	/** 收起当前对白 */
	void HideDialogue();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ClockText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EndingPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingTitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingDescriptionText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingCountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UMiniDialogueWidget> DialogueWidget;

private:
	UFUNCTION()
	void RequestRestart();

	void HandleDialogueOptionClicked(int32 OptionIndex);
};
