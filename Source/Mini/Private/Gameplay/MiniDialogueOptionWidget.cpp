#include "Gameplay/MiniDialogueOptionWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UMiniDialogueOptionWidget::NativeConstruct()
{
	Super::NativeConstruct();
	OptionButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UMiniDialogueOptionWidget::NativeDestruct()
{
	OptionButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
	Super::NativeDestruct();
}

void UMiniDialogueOptionWidget::SetupOption(int32 InOptionIndex, const FText& InLabel)
{
	OptionIndex = InOptionIndex;
	OptionLabelText->SetText(InLabel);
}

void UMiniDialogueOptionWidget::HandleClicked()
{
	OnOptionSelected.Broadcast(OptionIndex);
}
