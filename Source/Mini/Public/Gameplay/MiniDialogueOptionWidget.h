#pragma once

#include "Blueprint/UserWidget.h"
#include "Data/Interaction/MiniInteractionTypes.h"
#include "MiniDialogueOptionWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueOptionSelected, int32);

UCLASS()
class MINI_API UMiniDialogueOptionWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

public:
	/** 设置选项索引和文案 */
	void SetupOption(int32 InOptionIndex, const FText& InLabel);

	/** 设置动作与耗时 */
	void SetupOption(const FMiniDialogueResolvedOption& Option);

public:
	FOnMiniDialogueOptionSelected OnOptionSelected;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> OptionButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> OptionLabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ShortcutText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CostBadgeContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostBadgeText;

	/** 自定义动作样式 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue")
	void BP_OnOptionConfigured(const FMiniDialogueResolvedOption& Option);

private:
	UFUNCTION()
	void HandleClicked();

private:
	int32 OptionIndex = INDEX_NONE;
};
