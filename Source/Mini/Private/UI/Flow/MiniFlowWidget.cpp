#include "UI/Flow/MiniFlowWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "UI/Dialogue/MiniDialogueWidget.h"
#include "Gameplay/MiniFlowPlayerController.h"

#define LOCTEXT_NAMESPACE "MiniFlowWidget"

namespace
{
	void SetText(UTextBlock* TextBlock, const FText& Text)
	{
		if (TextBlock)
		{
			TextBlock->SetText(Text);
		}
	}

	void SetPanelVisible(UWidget* Panel, bool bVisible)
	{
		if (Panel)
		{
			Panel->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UMiniFlowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestRestart);
	}
	if (DialogueWidget)
	{
		DialogueWidget->OnOptionClicked.AddUObject(this, &ThisClass::HandleDialogueOptionClicked);
	}

	SetInteractionPrompt(FText::GetEmpty());
	HideEnding();
	HideQuestToast();
	HandleTransitionPhase({EMiniTransitionPhase::Finished});
}

void UMiniFlowWidget::NativeDestruct()
{
	HideQuestToast();
	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &ThisClass::RequestRestart);
	}
	if (DialogueWidget)
	{
		DialogueWidget->OnOptionClicked.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UMiniFlowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (FadeDuration > 0.0f)
	{
		const float Elapsed = GetWorld()->GetTimeSeconds() - FadeStartTime;
		const float Fraction = FMath::Clamp(Elapsed / FadeDuration, 0.0f, 1.0f);
		FadeOverlay->SetRenderOpacity(bFadeToBlack ? Fraction : 1.0f - Fraction);
		if (Fraction >= 1.0f)
		{
			FadeDuration = 0.0f;
		}
	}
}

bool UMiniFlowWidget::HandleTransitionPhase(const FMiniTransitionPhaseEvent& Event)
{
	if (!FadeOverlay)
	{
		return false;
	}

	FadeDuration = 0.0f;
	switch (Event.Phase)
	{
	case EMiniTransitionPhase::FadeOut:
	case EMiniTransitionPhase::FadeIn:
	{
		bFadeToBlack = Event.Phase == EMiniTransitionPhase::FadeOut;
		FadeDuration = Event.Duration;
		FadeStartTime = GetWorld()->GetTimeSeconds();
		FadeOverlay->SetVisibility(bFadeToBlack ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
		const bool bOpaque = FadeDuration > 0.0f ? !bFadeToBlack : bFadeToBlack;
		FadeOverlay->SetRenderOpacity(bOpaque ? 1.0f : 0.0f);
		break;
	}
	case EMiniTransitionPhase::BlackHold:
		FadeOverlay->SetVisibility(ESlateVisibility::Visible);
		FadeOverlay->SetRenderOpacity(1.0f);
		break;
	case EMiniTransitionPhase::Finished:
		FadeOverlay->SetVisibility(ESlateVisibility::Collapsed);
		FadeOverlay->SetRenderOpacity(0.0f);
		break;
	}
	return true;
}

void UMiniFlowWidget::SetClockText(const FText& Text)
{
	SetText(ClockText, Text);
}

void UMiniFlowWidget::SetHudTimeView(const FMiniHudTimeView& View)
{
	SetClockText(View.CombinedClockText);
	if (ClockText && DayText && TimeText && PeriodText && WeatherText)
	{
		ClockText->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetText(DayText, View.DayText);
	SetText(TimeText, View.TimeText);
	SetText(PeriodText, View.PeriodText);
	SetText(WeatherText, View.WeatherText);
	BP_OnHudTimeUpdated(View);
}

void UMiniFlowWidget::SetHudQuestView(const FMiniHudQuestView& View)
{
	TArray<FText> Lines;
	Lines.Reserve(View.ActiveQuests.Num());
	for (const FMiniHudQuestEntry& Entry : View.ActiveQuests)
	{
		const FText& Format = Entry.Category == EMiniQuestCategory::KeyPreparation
			? LOCTEXT("KeyQuest", "· [关键] {0}") : LOCTEXT("OptionalQuest", "· {0}");
		Lines.Add(FText::Format(Format, Entry.DisplayName));
	}

	SetText(QuestTrackerText, FText::Join(FText::FromString(TEXT("\n")), Lines));
	SetPanelVisible(QuestTrackerPanel ? QuestTrackerPanel.Get() : QuestTrackerText.Get(), bClockVisible && !Lines.IsEmpty());
	BP_OnHudQuestUpdated(View);
}

void UMiniFlowWidget::ShowQuestToast(const FMiniHudQuestToast& Toast, float DurationSeconds)
{
	UWorld* World = GetWorld();
	if (!World || DurationSeconds <= 0.0f)
	{
		return;
	}

	SetText(QuestToastText, Toast.MessageText);
	SetPanelVisible(QuestToastPanel ? QuestToastPanel.Get() : QuestToastText.Get(), true);
	World->GetTimerManager().SetTimer(QuestToastTimer, this, &ThisClass::HideQuestToast, DurationSeconds);
	BP_OnQuestToastShown(Toast);
}

void UMiniFlowWidget::HideQuestToast()
{
	const bool bWasShowing = QuestToastTimer.IsValid();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QuestToastTimer);
	}

	SetPanelVisible(QuestToastPanel ? QuestToastPanel.Get() : QuestToastText.Get(), false);
	if (bWasShowing)
	{
		BP_OnQuestToastHidden();
	}
}

void UMiniFlowWidget::SetInteractionPrompt(const FText& Text)
{
	UWidget* Panel = PromptContainer ? PromptContainer.Get() : PromptText.Get();
	const bool bHasPrompt = !Text.IsEmpty();
	const bool bVisibilityChanged = bPromptVisible != bHasPrompt;
	bPromptVisible = bHasPrompt;
	SetText(PromptText, Text);
	SetPanelVisible(Panel, bHasPrompt);
	if (bVisibilityChanged)
	{
		BP_OnPromptVisibilityChanged(bHasPrompt);
	}
}

void UMiniFlowWidget::ShowEnding(const FMiniEndingResult& Result)
{
	SetText(EndingTitleText, Result.Title);
	SetText(EndingDescriptionText, Result.Description);
	SetText(EndingCountText, FText::Format(LOCTEXT("EndingCount", "关键筹备  {0} / {1}"),
		FText::AsNumber(Result.CompletedKeyQuestCount), FText::AsNumber(Result.TotalKeyQuestCount)));
	SetText(EndingHintText, LOCTEXT("EndingHint", "按 Enter 或点击按钮重新开始"));
	if (EndingPanel)
	{
		EndingPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	BP_OnEndingPresented(Result);
}

void UMiniFlowWidget::HideEnding()
{
	const bool bWasVisible = EndingPanel && EndingPanel->IsVisible();
	SetPanelVisible(EndingPanel, false);
	if (bWasVisible)
	{
		BP_OnEndingHidden();
	}
}

void UMiniFlowWidget::SetClockVisible(bool bVisible)
{
	bClockVisible = bVisible;
	if (HudPanel)
	{
		SetPanelVisible(HudPanel, bVisible);
	}
	else
	{
		SetPanelVisible(ClockText, bVisible && !(DayText && TimeText && PeriodText && WeatherText));
		SetPanelVisible(DayText, bVisible);
		SetPanelVisible(TimeText, bVisible);
		SetPanelVisible(PeriodText, bVisible);
		SetPanelVisible(WeatherText, bVisible);
	}
	SetPanelVisible(QuestTrackerPanel ? QuestTrackerPanel.Get() : QuestTrackerText.Get(),
		bVisible && QuestTrackerText && !QuestTrackerText->GetText().IsEmpty());
}

void UMiniFlowWidget::ShowDialogue(const FMiniActiveDialogueView& View)
{
	if (DialogueWidget)
	{
		DialogueWidget->ShowDialogueView(View);
	}
}

void UMiniFlowWidget::HideDialogue()
{
	if (DialogueWidget)
	{
		DialogueWidget->HideDialogueView();
	}
}

void UMiniFlowWidget::RequestRestart()
{
	if (AMiniFlowPlayerController* Controller = Cast<AMiniFlowPlayerController>(GetOwningPlayer()))
	{
		Controller->RestartFromEnding();
	}
}

void UMiniFlowWidget::HandleDialogueOptionClicked(int32 OptionIndex)
{
	if (AMiniFlowPlayerController* Controller = Cast<AMiniFlowPlayerController>(GetOwningPlayer()))
	{
		Controller->SelectDialogueOption(OptionIndex);
	}
}

#undef LOCTEXT_NAMESPACE
