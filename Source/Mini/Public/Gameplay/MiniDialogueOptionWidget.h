#pragma once

#include "Blueprint/UserWidget.h"
#include "MiniDialogueOptionWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniDialogueOptionSelected, int32);

UCLASS()
class MINI_API UMiniDialogueOptionWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

public:
	/** 设置选项索引和文案 */
	void SetupOption(int32 InOptionIndex, const FText& InLabel);

public:
	FOnMiniDialogueOptionSelected OnOptionSelected;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> OptionButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> OptionLabelText;

private:
	UFUNCTION()
	void HandleClicked();

private:
	int32 OptionIndex = INDEX_NONE;
};
