#include "UI/Dialogue/MiniDialogueOptionWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

#define LOCTEXT_NAMESPACE "MiniDialogueOptionWidget"

void UMiniDialogueOptionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (OptionButton)
	{
		// UE 5.4 仅在构建 Slate 控件时读取此属性。
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		OptionButton->IsFocusable = false;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
	}
}

void UMiniDialogueOptionWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (OptionButton)
	{
		OptionButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
	}
}

void UMiniDialogueOptionWidget::NativeDestruct()
{
	if (OptionButton)
	{
		OptionButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
	}
	Super::NativeDestruct();
}

void UMiniDialogueOptionWidget::SetupOption(int32 InOptionIndex, const FText& InLabel)
{
	FMiniDialogueResolvedOption Option;
	Option.OptionIndex = InOptionIndex;
	Option.DisplayText = InLabel;
	SetupOption(Option);
}

void UMiniDialogueOptionWidget::SetupOption(const FMiniDialogueResolvedOption& Option)
{
	OptionIndex = Option.OptionIndex;
	const bool bShowShortcut = OptionIndex >= 0 && OptionIndex < 4;
	const bool bShowCost = CostBadgeText && Option.CostHours > 0;

	if (OptionLabelText)
	{
		OptionLabelText->SetText(bShowCost && !Option.LabelWithoutCost.IsEmpty() ? Option.LabelWithoutCost : Option.DisplayText);
	}
	if (ShortcutText)
	{
		ShortcutText->SetText(bShowShortcut ? FText::AsNumber(OptionIndex + 1) : FText::GetEmpty());
		ShortcutText->SetVisibility(bShowShortcut ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CostBadgeText)
	{
		CostBadgeText->SetText(bShowCost
			? FText::Format(LOCTEXT("Cost", "耗时 {0} 小时"), FText::AsNumber(Option.CostHours)) : FText::GetEmpty());
		CostBadgeText->SetVisibility(bShowCost ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CostBadgeContainer)
	{
		CostBadgeContainer->SetVisibility(bShowCost ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	BP_OnOptionConfigured(Option);
}

void UMiniDialogueOptionWidget::HandleClicked()
{
	OnOptionSelected.Broadcast(OptionIndex);
}

#undef LOCTEXT_NAMESPACE
