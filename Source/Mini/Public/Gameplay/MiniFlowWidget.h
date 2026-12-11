#pragma once

#include "Blueprint/UserWidget.h"
#include "MiniFlowWidget.generated.h"

struct FMiniEndingResult;
class STextBlock;
class SVerticalBox;

UCLASS()
class MINI_API UMiniFlowWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

public:
	// 更新时刻
	void SetClockText(const FText& Text);

	// 更新交互提示
	void SetInteractionPrompt(const FText& Text);

	// 显示结局
	void ShowEnding(const FMiniEndingResult& Result);

	// 关闭结局
	void HideEnding();

	// 显隐日程
	void SetClockVisible(bool bVisible);

private:
	FReply RequestRestart();

	TSharedPtr<STextBlock> Clock;

	TSharedPtr<STextBlock> Prompt;

	TSharedPtr<SVerticalBox> Ending;

	TSharedPtr<STextBlock> EndingTitle;

	TSharedPtr<STextBlock> EndingDescription;

	TSharedPtr<STextBlock> EndingCount;
};
