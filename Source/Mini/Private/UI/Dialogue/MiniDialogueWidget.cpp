#include "UI/Dialogue/MiniDialogueWidget.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/Interaction/MiniInteractionTypes.h"
#include "UI/Dialogue/MiniDialogueOptionWidget.h"

#define LOCTEXT_NAMESPACE "MiniDialogueWidget"

void UMiniDialogueWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!bDialogueOpen)
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMiniDialogueWidget::NativeDestruct()
{
	HideDialogueView();
	Super::NativeDestruct();
}

void UMiniDialogueWidget::ShowDialogueView(const FMiniActiveDialogueView& View)
{
	if (SpeakerNameText)
	{
		SpeakerNameText->SetText(View.SpeakerName);
	}
	if (SpeakerPanel)
	{
		SpeakerPanel->SetVisibility(View.SpeakerName.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (BodyText)
	{
		BodyText->SetText(View.BodyText);
	}

	ClearOptions();
	if (OptionsBox && ensureMsgf(OptionWidgetClass, TEXT("Configure Option Widget Class on %s."), *GetClass()->GetName()))
	{
		for (const FMiniDialogueResolvedOption& Option : View.Options)
		{
			if (UMiniDialogueOptionWidget* Widget = CreateWidget<UMiniDialogueOptionWidget>(this, OptionWidgetClass))
			{
				Widget->SetupOption(Option);
				Widget->OnOptionSelected.AddUObject(this, &ThisClass::HandleOptionSelected);
				OptionsBox->AddChild(Widget);
			}
		}
	}

	if (ControlHintText)
	{
		FText Hint = LOCTEXT("NoOptions", "Esc 关闭");
		const int32 ShortcutCount = FMath::Min(View.Options.Num(), 4);
		if (ShortcutCount == 1)
		{
			Hint = LOCTEXT("OneOption", "点击选项或按 1 选择 · Esc 关闭");
		}
		else if (ShortcutCount > 1)
		{
			Hint = FText::Format(LOCTEXT("OptionRange", "点击选项或按 1–{0} 选择 · Esc 关闭"), FText::AsNumber(ShortcutCount));
		}
		ControlHintText->SetText(Hint);
	}

	const bool bWasOpen = bDialogueOpen;
	bDialogueOpen = true;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (bWasOpen)
	{
		BP_OnDialogueUpdated();
	}
	else
	{
		BP_OnDialogueOpened(View.SpeakerName);
	}
}

void UMiniDialogueWidget::HideDialogueView()
{
	const bool bWasOpen = bDialogueOpen;
	bDialogueOpen = false;
	SetVisibility(ESlateVisibility::Collapsed);
	ClearOptions();
	if (bWasOpen)
	{
		BP_OnDialogueClosed();
	}
}

void UMiniDialogueWidget::ClearOptions()
{
	if (!OptionsBox)
	{
		return;
	}

	for (UWidget* Child : OptionsBox->GetAllChildren())
	{
		if (UMiniDialogueOptionWidget* Option = Cast<UMiniDialogueOptionWidget>(Child))
		{
			Option->OnOptionSelected.RemoveAll(this);
		}
	}
	OptionsBox->ClearChildren();
}

void UMiniDialogueWidget::HandleOptionSelected(int32 OptionIndex)
{
	OnOptionClicked.Broadcast(OptionIndex);
}

#undef LOCTEXT_NAMESPACE
