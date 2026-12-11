#pragma once

#include "Blueprint/UserWidget.h"
#include "MiniNpcNameplateWidget.generated.h"

class UBorder;
class UTextBlock;

UCLASS()
class MINI_API UMiniNpcNameplateWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

public:
	/** 更新名称与日程 */
	void UpdateNameplate(const FText& DisplayName, const FText& StatusLabel, const FLinearColor& AccentColor);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	/** 刷新角色铭牌 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Nameplate")
	void BP_OnNameplateUpdated(const FText& DisplayName, const FText& StatusLabel, const FLinearColor& AccentColor);

private:
	UPROPERTY(Transient)
	TObjectPtr<UBorder> DefaultAccentBar;
};
