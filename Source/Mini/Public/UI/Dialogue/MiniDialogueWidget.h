#pragma once

#include "Blueprint/UserWidget.h"
#include "MiniDialogueWidget.generated.h"

class UMiniDialogueOptionWidget;
class UPanelWidget;
class UTextBlock;
struct FMiniActiveDialogueView;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueOptionClicked, int32);

UCLASS()
class MINI_API UMiniDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

public:
	/** 展示对白及其选项 */
	void ShowDialogueView(const FMiniActiveDialogueView& View);

	/** 隐藏对白并清除选项 */
	void HideDialogueView();

public:
	FOnMiniDialogueOptionClicked OnOptionClicked;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SpeakerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BodyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> OptionsBox;

	/** 选项条目蓝图 */
	UPROPERTY(EditDefaultsOnly, Category = "Dialogue")
	TSubclassOf<UMiniDialogueOptionWidget> OptionWidgetClass;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SpeakerPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ControlHintText;

	/** 对话打开 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue")
	void BP_OnDialogueOpened(const FText& SpeakerName);

	/** 对话换页 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue")
	void BP_OnDialogueUpdated();

	/** 对话关闭 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue")
	void BP_OnDialogueClosed();

private:
	void HandleOptionSelected(int32 OptionIndex);

	void ClearOptions();

	bool bDialogueOpen = false;
};
