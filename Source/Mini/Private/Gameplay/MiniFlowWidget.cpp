#include "Gameplay/MiniFlowWidget.h"
#include "Data/Flow/MiniFlowTypes.h"
#include "Gameplay/MiniFlowPlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MiniFlowWidget"

TSharedRef<SWidget> UMiniFlowWidget::RebuildWidget()
{
	const FLinearColor Gold(1.0f, 0.75f, 0.40f);
	const FLinearColor TextColor(0.92f, 0.88f, 0.81f);
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(26.0f)
		[
			SAssignNew(Clock, STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			.ColorAndOpacity(TextColor)
			.ShadowOffset(FVector2D(1.0f, 2.0f))
			.ShadowColorAndOpacity(FLinearColor::Black)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(24.0f, 0.0f, 24.0f, 65.0f))
		[
			SAssignNew(Prompt, STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
			.ColorAndOpacity(TextColor)
			.ShadowOffset(FVector2D(1.0f, 2.0f))
			.ShadowColorAndOpacity(FLinearColor::Black)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(520.0f)
			[
				SAssignNew(Ending, SVerticalBox).Visibility(EVisibility::Collapsed)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 18.0f)
				[
					SAssignNew(EndingTitle, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 38))
					.ColorAndOpacity(Gold)
					.Justification(ETextJustify::Center)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 16.0f)
				[
					SAssignNew(EndingDescription, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 20))
					.ColorAndOpacity(TextColor)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 35.0f)
				[
					SAssignNew(EndingCount, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
					.ColorAndOpacity(TextColor)
					.Justification(ETextJustify::Center)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SButton).ContentPadding(FMargin(26.0f, 10.0f))
					.OnClicked(FOnClicked::CreateUObject(this, &ThisClass::RequestRestart))
					[
						SNew(STextBlock).Text(LOCTEXT("Restart", "重新开始"))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
					]
				]
			]
		];
}

void UMiniFlowWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Clock.Reset();
	Prompt.Reset();
	Ending.Reset();
	EndingTitle.Reset();
	EndingDescription.Reset();
	EndingCount.Reset();
}

void UMiniFlowWidget::SetClockText(const FText& Text)
{
	Clock->SetText(Text);
}

void UMiniFlowWidget::SetInteractionPrompt(const FText& Text)
{
	Prompt->SetText(Text);
}

void UMiniFlowWidget::ShowEnding(const FMiniEndingResult& Result)
{
	EndingTitle->SetText(Result.Title);
	EndingDescription->SetText(Result.Description);
	EndingCount->SetText(FText::Format(LOCTEXT("EndingCount", "关键筹备  {0} / {1}"),
		FText::AsNumber(Result.CompletedKeyQuestCount), FText::AsNumber(Result.TotalKeyQuestCount)));
	Ending->SetVisibility(EVisibility::Visible);
}

void UMiniFlowWidget::HideEnding()
{
	Ending->SetVisibility(EVisibility::Collapsed);
}

void UMiniFlowWidget::SetClockVisible(bool bVisible)
{
	Clock->SetVisibility(bVisible ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}

FReply UMiniFlowWidget::RequestRestart()
{
	CastChecked<AMiniFlowPlayerController>(GetOwningPlayer())->RestartFromEnding();
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
