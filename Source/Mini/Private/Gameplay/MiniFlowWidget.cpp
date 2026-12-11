#include "Gameplay/MiniFlowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/Flow/MiniFlowTypes.h"
#include "Gameplay/MiniDialogueWidget.h"
#include "Gameplay/MiniFlowPlayerController.h"

#define LOCTEXT_NAMESPACE "MiniFlowWidget"

void UMiniFlowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RestartButton->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestRestart);
	DialogueWidget->OnOptionClicked.AddUObject(this, &ThisClass::HandleDialogueOptionClicked);
	HideEnding();
}

void UMiniFlowWidget::NativeDestruct()
{
	RestartButton->OnClicked.RemoveDynamic(this, &ThisClass::RequestRestart);
	DialogueWidget->OnOptionClicked.RemoveAll(this);
	Super::NativeDestruct();
}

void UMiniFlowWidget::SetClockText(const FText& Text)
{
	ClockText->SetText(Text);
}

void UMiniFlowWidget::SetInteractionPrompt(const FText& Text)
{
	PromptText->SetText(Text);
}

void UMiniFlowWidget::ShowEnding(const FMiniEndingResult& Result)
{
	EndingTitleText->SetText(Result.Title);
	EndingDescriptionText->SetText(Result.Description);
	EndingCountText->SetText(FText::Format(LOCTEXT("EndingCount", "关键筹备  {0} / {1}"),
		FText::AsNumber(Result.CompletedKeyQuestCount), FText::AsNumber(Result.TotalKeyQuestCount)));
	EndingPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMiniFlowWidget::HideEnding()
{
	EndingPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UMiniFlowWidget::SetClockVisible(bool bVisible)
{
	ClockText->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UMiniFlowWidget::ShowDialogue(const FMiniActiveDialogueView& View)
{
	DialogueWidget->ShowDialogueView(View);
}

void UMiniFlowWidget::HideDialogue()
{
	DialogueWidget->HideDialogueView();
}

void UMiniFlowWidget::RequestRestart()
{
	CastChecked<AMiniFlowPlayerController>(GetOwningPlayer())->RestartFromEnding();
}

void UMiniFlowWidget::HandleDialogueOptionClicked(int32 OptionIndex)
{
	CastChecked<AMiniFlowPlayerController>(GetOwningPlayer())->SelectDialogueOption(OptionIndex);
}

#undef LOCTEXT_NAMESPACE
