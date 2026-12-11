#include "Gameplay/MiniFlowPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Gameplay/MiniFlowWidget.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

#define LOCTEXT_NAMESPACE "MiniFlowPlayer"

void AMiniFlowPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	if (!ensureMsgf(FlowWidgetClass, TEXT("Configure Flow Widget Class on %s."), *GetClass()->GetName()))
	{
		return;
	}

	FlowWidget = CreateWidget<UMiniFlowWidget>(this, FlowWidgetClass);
	if (!ensure(FlowWidget))
	{
		return;
	}
	FlowWidget->AddToPlayerScreen(10);

	UMiniQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>();
	Quest->OnQuestStateChanged.AddUObject(this, &ThisClass::HandleQuestChanged);
	FlowWidget->SetHudQuestView(MiniHud::BuildQuestView(*Quest));

	UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>();
	Interaction->OnDialogueOpened.AddUObject(this, &ThisClass::HandleDialogueOpened);
	Interaction->OnDialogueUpdated.AddUObject(this, &ThisClass::HandleDialogueUpdated);
	Interaction->OnDialogueClosed.AddUObject(this, &ThisClass::HandleDialogueClosed);

	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	Flow->OnTransitionPhaseChanged.AddUObject(this, &ThisClass::HandleTransition);
	Flow->OnEndingPresented.AddUObject(this, &ThisClass::HandleEndingPresented);
	Flow->OnEndingClosed.AddUObject(this, &ThisClass::HandleEndingClosed);

	UMiniWorldDirectorSubsystem* WorldDirector = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>();
	WorldDirector->OnWorldPresentationRefreshed.AddUObject(this, &ThisClass::HandleWorldRefreshed);
	HandleWorldRefreshed({EMiniWorldRefreshReason::InitialSync, WorldDirector->GetCurrentSnapshot()});
	GetWorldTimerManager().SetTimer(PromptTimer, this, &ThisClass::UpdatePrompt, 0.12f, true);
}

void AMiniFlowPlayerController::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PromptTimer);
	if (FlowWidget)
	{
		GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>()->OnQuestStateChanged.RemoveAll(this);
		PendingCompletionToast.Reset();
		if (UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>())
		{
			Flow->OnTransitionPhaseChanged.RemoveAll(this);
			Flow->OnEndingPresented.RemoveAll(this);
			Flow->OnEndingClosed.RemoveAll(this);
		}
		if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
		{
			Director->OnWorldPresentationRefreshed.RemoveAll(this);
		}
		if (UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>())
		{
			Interaction->OnDialogueOpened.RemoveAll(this);
			Interaction->OnDialogueUpdated.RemoveAll(this);
			Interaction->OnDialogueClosed.RemoveAll(this);
			Interaction->CloseDialogue();
		}
		FlowWidget->RemoveFromParent();
		FlowWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AMiniFlowPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ThisClass::Interact);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ThisClass::RestartFromEnding);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::CancelDialogue);

	const FKey OptionKeys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(OptionKeys); ++Index)
	{
		FInputKeyBinding Binding(FInputChord(OptionKeys[Index]), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ThisClass::SelectDialogueOption, Index);
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}
}

void AMiniFlowPlayerController::Interact()
{
	const UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (!FlowWidget || !GetPawn() || Flow->IsBusy() || Flow->IsGameplayInputLocked())
	{
		return;
	}

	UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>();
	FText Prompt;
	if (UMiniInteractableComponent* Target = Interaction->FindBestInteractable(GetPawn()->GetActorLocation(), Prompt))
	{
		Interaction->TryBeginInteraction(Target);
	}
}

void AMiniFlowPlayerController::RestartFromEnding()
{
	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (Flow->GetCurrentState() == EMiniFlowState::EndingScreen)
	{
		Flow->RequestResetGame();
	}
}

void AMiniFlowPlayerController::SelectDialogueOption(int32 OptionIndex)
{
	GetWorld()->GetSubsystem<UMiniInteractionSubsystem>()->SelectOption(OptionIndex);
}

void AMiniFlowPlayerController::CancelDialogue()
{
	GetWorld()->GetSubsystem<UMiniInteractionSubsystem>()->CloseDialogue();
}

void AMiniFlowPlayerController::UpdatePrompt()
{
	const UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	FText Prompt;
	if (GetPawn() && !Flow->IsBusy() && !Flow->IsGameplayInputLocked())
	{
		GetWorld()->GetSubsystem<UMiniInteractionSubsystem>()->FindBestInteractable(GetPawn()->GetActorLocation(), Prompt);
	}
	SetPrompt(Prompt);
}

void AMiniFlowPlayerController::SetPrompt(const FText& Prompt)
{
	if (!LastPromptText.EqualTo(Prompt))
	{
		LastPromptText = Prompt;
		FlowWidget->SetInteractionPrompt(Prompt);
	}
}

void AMiniFlowPlayerController::HandleDialogueOpened(const FMiniActiveDialogueView& View)
{
	SetPrompt(FText::GetEmpty());
	FlowWidget->ShowDialogue(View);
	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void AMiniFlowPlayerController::HandleDialogueUpdated(const FMiniActiveDialogueView& View)
{
	FlowWidget->ShowDialogue(View);
}

void AMiniFlowPlayerController::HandleDialogueClosed(EMiniDialogueCloseReason)
{
	FlowWidget->HideDialogue();
	const UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (Flow->GetCurrentState() != EMiniFlowState::EndingScreen)
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
	}
}

void AMiniFlowPlayerController::HandleTransition(const FMiniTransitionPhaseEvent& Event)
{
	if (Event.Phase == EMiniTransitionPhase::FadeOut || Event.Phase == EMiniTransitionPhase::BlackHold)
	{
		SetPrompt(FText::GetEmpty());
		FlowWidget->HideQuestToast();
	}

	if (!FlowWidget->HandleTransitionPhase(Event))
	{
		switch (Event.Phase)
		{
		case EMiniTransitionPhase::FadeOut:
			FlowWidget->SetClockVisible(false);
			PlayerCameraManager->StartCameraFade(0.0f, 1.0f, Event.Duration, FLinearColor::Black, false, true);
			break;
		case EMiniTransitionPhase::BlackHold:
			FlowWidget->SetClockVisible(false);
			PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
			break;
		case EMiniTransitionPhase::FadeIn:
			PlayerCameraManager->StartCameraFade(1.0f, 0.0f, Event.Duration, FLinearColor::Black, false, false);
			break;
		case EMiniTransitionPhase::Finished:
			PlayerCameraManager->StopCameraFade();
			FlowWidget->SetClockVisible(true);
			break;
		}
	}

	if (Event.Phase == EMiniTransitionPhase::Finished)
	{
		UpdatePrompt();
		if (PendingCompletionToast.IsSet())
		{
			FlowWidget->ShowQuestToast(PendingCompletionToast.GetValue());
			PendingCompletionToast.Reset();
		}
	}
}

void AMiniFlowPlayerController::HandleEndingPresented(const FMiniEndingResult& Result)
{
	PendingCompletionToast.Reset();
	FlowWidget->HideQuestToast();
	FlowWidget->ShowEnding(Result);
	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void AMiniFlowPlayerController::HandleEndingClosed()
{
	FlowWidget->HideEnding();
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void AMiniFlowPlayerController::HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event)
{
	const UMiniTimeSubsystem* Time = GetGameInstance()->GetSubsystem<UMiniTimeSubsystem>();
	FlowWidget->SetHudTimeView(MiniHud::BuildTimeView(Time->GetCurrentTimeSnapshot()));
	if (Event.Reason == EMiniWorldRefreshReason::DebugRefresh)
	{
		PendingCompletionToast.Reset();
		FlowWidget->HideQuestToast();
		UpdatePrompt();
	}
}

void AMiniFlowPlayerController::HandleQuestChanged(const FMiniQuestStateChangeEvent& Event)
{
	const UMiniQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>();
	FlowWidget->SetHudQuestView(MiniHud::BuildQuestView(*Quest));

	if (Event.Reason == EMiniQuestChangeReason::Reset || Event.Reason == EMiniQuestChangeReason::DebugOverride)
	{
		PendingCompletionToast.Reset();
		FlowWidget->HideQuestToast();
		return;
	}
	if (Event.Reason == EMiniQuestChangeReason::Expire)
	{
		// 同一结算窗口内，时间推进可能令其他任务过期。
		return;
	}

	const FMiniQuestDefinition* Definition = Quest->GetQuestDefinition(Event.QuestTag);
	if (!Definition)
	{
		return;
	}

	const bool bCompleted = Event.Reason == EMiniQuestChangeReason::Complete;
	const bool bBusy = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>()->IsBusy();
	const FText Format = bCompleted ? LOCTEXT("QuestCompleted", "已完成：{0}") : LOCTEXT("QuestAccepted", "已接取：{0}");
	const FMiniHudQuestToast Toast{Definition->DisplayName, Event.CurrentState, FText::Format(Format, Definition->DisplayName)};
	if (bCompleted && bBusy)
	{
		PendingCompletionToast = Toast;
	}
	else if (!bBusy)
	{
		FlowWidget->ShowQuestToast(Toast);
	}
}

#undef LOCTEXT_NAMESPACE
