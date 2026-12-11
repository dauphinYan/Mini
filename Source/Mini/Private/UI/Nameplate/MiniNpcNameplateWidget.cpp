#include "UI/Nameplate/MiniNpcNameplateWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UMiniNpcNameplateWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
		Background->SetBrushColor(FLinearColor(0.012f, 0.008f, 0.006f, 0.85f));
		Background->SetPadding(FMargin(12.0f, 5.0f));
		SetVisibility(ESlateVisibility::HitTestInvisible);
		WidgetTree->RootWidget = Background;

		UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>();
		Background->SetContent(Stack);

		USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>();
		AccentSize->SetHeightOverride(3.0f);
		DefaultAccentBar = WidgetTree->ConstructWidget<UBorder>();
		AccentSize->SetContent(DefaultAccentBar);
		Stack->AddChildToVerticalBox(AccentSize);

		NameText = WidgetTree->ConstructWidget<UTextBlock>();
		NameText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 15));
		NameText->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("F7EFE2"))));
		NameText->SetJustification(ETextJustify::Center);
		Stack->AddChildToVerticalBox(NameText);

		StatusText = WidgetTree->ConstructWidget<UTextBlock>();
		StatusText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12));
		StatusText->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("BFA98E"))));
		StatusText->SetJustification(ETextJustify::Center);
		Stack->AddChildToVerticalBox(StatusText);
	}

	return Super::RebuildWidget();
}

void UMiniNpcNameplateWidget::UpdateNameplate(const FText& DisplayName, const FText& StatusLabel, const FLinearColor& AccentColor)
{
	if (NameText)
	{
		NameText->SetText(DisplayName);
	}
	if (StatusText)
	{
		StatusText->SetText(StatusLabel);
		StatusText->SetVisibility(StatusLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (DefaultAccentBar)
	{
		DefaultAccentBar->SetBrushColor(AccentColor);
	}
	BP_OnNameplateUpdated(DisplayName, StatusLabel, AccentColor);
}
