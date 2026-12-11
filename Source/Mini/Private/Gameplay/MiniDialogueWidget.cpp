#include "Gameplay/MiniDialogueWidget.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/Interaction/MiniInteractionTypes.h"
#include "Gameplay/MiniDialogueOptionWidget.h"

void UMiniDialogueWidget::NativeConstruct()
{
	Super::NativeConstruct();
	HideDialogueView();
}

void UMiniDialogueWidget::NativeDestruct()
{
	ClearOptions();
	Super::NativeDestruct();
}

void UMiniDialogueWidget::ShowDialogueView(const FMiniActiveDialogueView& View)
{
	SpeakerNameText->SetText(View.SpeakerName);
	BodyText->SetText(View.BodyText);
	ClearOptions();

	if (ensureMsgf(OptionWidgetClass, TEXT("Configure Option Widget Class on %s."), *GetClass()->GetName()))
	{
		for (const FMiniDialogueResolvedOption& Option : View.Options)
		{
			UMiniDialogueOptionWidget* Widget = CreateWidget<UMiniDialogueOptionWidget>(GetOwningPlayer(), OptionWidgetClass);
			Widget->SetupOption(Option.OptionIndex, Option.DisplayText);
			Widget->OnOptionSelected.AddUObject(this, &ThisClass::HandleOptionSelected);
			OptionsBox->AddChild(Widget);
		}
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMiniDialogueWidget::HideDialogueView()
{
	SetVisibility(ESlateVisibility::Collapsed);
	ClearOptions();
}

void UMiniDialogueWidget::ClearOptions()
{
	for (UWidget* Child : OptionsBox->GetAllChildren())
	{
		CastChecked<UMiniDialogueOptionWidget>(Child)->OnOptionSelected.RemoveAll(this);
	}
	OptionsBox->ClearChildren();
}

void UMiniDialogueWidget::HandleOptionSelected(int32 OptionIndex)
{
	OnOptionClicked.Broadcast(OptionIndex);
}
