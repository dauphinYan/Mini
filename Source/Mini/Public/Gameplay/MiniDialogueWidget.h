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

private:
	void HandleOptionSelected(int32 OptionIndex);

	void ClearOptions();
};
