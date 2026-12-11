#include "Gameplay/MiniFlowPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Data/MiniGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Gameplay/MiniFlowPoint.h"
#include "Gameplay/MiniFlowWidget.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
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
	FlowWidget->AddToPlayerScreen();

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
}

void AMiniFlowPlayerController::Interact()
{
	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (Flow->IsBusy() || Flow->IsGameplayInputLocked())
	{
		return;
	}

	FText Prompt;
	if (AMiniFlowPoint* Point = FindNearbyPoint(Prompt))
	{
		Point->Interact();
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

void AMiniFlowPlayerController::UpdatePrompt()
{
	const UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	FText Prompt;
	if (!Flow->IsBusy() && !Flow->IsGameplayInputLocked())
	{
		FindNearbyPoint(Prompt);
	}
	FlowWidget->SetInteractionPrompt(Prompt);
}

AMiniFlowPoint* AMiniFlowPlayerController::FindNearbyPoint(FText& OutPrompt) const
{
	const APawn* PlayerPawn = GetPawn();
	if (!PlayerPawn)
	{
		return nullptr;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	AMiniFlowPoint* Nearest = nullptr;
	double NearestDistanceSq = TNumericLimits<double>::Max();
	for (TActorIterator<AMiniFlowPoint> It(GetWorld()); It; ++It)
	{
		const double DistanceSq = FVector::DistSquared2D(PlayerLocation, It->GetActorLocation());
		if (DistanceSq < NearestDistanceSq && It->IsInRange(PlayerLocation))
		{
			const FText Text = It->GetInteractionPrompt();
			if (!Text.IsEmpty())
			{
				Nearest = *It;
				NearestDistanceSq = DistanceSq;
				OutPrompt = Text;
			}
		}
	}
	return Nearest;
}

void AMiniFlowPlayerController::HandleTransition(const FMiniTransitionPhaseEvent& Event)
{
	switch (Event.Phase)
	{
	case EMiniTransitionPhase::FadeOut:
		FlowWidget->SetInteractionPrompt(FText::GetEmpty());
		FlowWidget->SetClockVisible(false);
		PlayerCameraManager->StartCameraFade(0.0f, 1.0f, Event.Duration, FLinearColor::Black, false, true);
		break;
	case EMiniTransitionPhase::BlackHold:
		FlowWidget->SetInteractionPrompt(FText::GetEmpty());
		FlowWidget->SetClockVisible(false);
		PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
		break;
	case EMiniTransitionPhase::FadeIn:
		PlayerCameraManager->StartCameraFade(1.0f, 0.0f, Event.Duration, FLinearColor::Black, false, false);
		break;
	case EMiniTransitionPhase::Finished:
		PlayerCameraManager->StopCameraFade();
		FlowWidget->SetClockVisible(true);
		UpdatePrompt();
		break;
	}
}

void AMiniFlowPlayerController::HandleEndingPresented(const FMiniEndingResult& Result)
{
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

void AMiniFlowPlayerController::HandleWorldRefreshed(const FMiniWorldRefreshEvent&)
{
	const UMiniTimeSubsystem* Time = GetGameInstance()->GetSubsystem<UMiniTimeSubsystem>();
	const FMiniTimeSnapshot Snapshot = Time->GetCurrentTimeSnapshot();
	using namespace MiniGameplayTags;
	FText Weather = LOCTEXT("Sunny", "晴");
	if (Snapshot.WeatherTag == Time_Weather_Rainy)
	{
		Weather = LOCTEXT("Rain", "雨");
	}
	else if (Snapshot.WeatherTag == Time_Weather_Cloudy)
	{
		Weather = LOCTEXT("Cloudy", "阴");
	}
	else if (Snapshot.WeatherTag == Time_Weather_FestivalNight)
	{
		Weather = LOCTEXT("FestivalNight", "祭典夜");
	}

	FlowWidget->SetClockText(FText::Format(LOCTEXT("Clock", "第 {0} 天   {1}:00   {2}"),
		FText::AsNumber(Snapshot.Day), FText::AsNumber(Snapshot.Hour), Weather));
}

#undef LOCTEXT_NAMESPACE
