#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Data/Flow/MiniFlowConfig.h"
#include "Data/Flow/MiniFlowSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

DEFINE_LOG_CATEGORY(LogMiniFlow);

namespace
{
	template <typename T>
	bool IsConfigured(const T* Subsystem)
	{
		if (Subsystem && Subsystem->HasValidConfig())
		{
			return true;
		}

		UE_LOG(LogMiniFlow, Error, TEXT("Game flow requires %s with valid configuration."), *T::StaticClass()->GetName());
		ensureMsgf(false, TEXT("Initialize and configure the required game flow dependency."));
		return false;
	}
}

bool UMiniGameFlowSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE)
		&& Super::ShouldCreateSubsystem(Outer);
}

void UMiniGameFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMiniWorldDirectorSubsystem>();

	const TSoftObjectPtr<UMiniFlowConfig>& Asset = GetDefault<UMiniFlowSettings>()->FlowConfig;
	FlowConfig = Asset.LoadSynchronous();
	if (!FlowConfig || !FlowConfig->HasValidDefinitions())
	{
		UE_LOG(LogMiniFlow, Error, TEXT("Failed to load a valid game flow config: %s."), *Asset.ToString());
		ensureAlwaysMsgf(false, TEXT("Bind and validate the config in Mini Flow Settings."));
		FlowConfig = nullptr;
	}
}

void UMiniGameFlowSubsystem::Deinitialize()
{
	ClearTransitionTimer();
	InputLockMask = 0;
	ApplyInputLockToController();

	CurrentState = EMiniFlowState::FreePlay;
	PendingRequest = {};
	LastEndingResult = {};
	bHasEndingResult = false;
	FlowConfig = nullptr;

	OnFlowStateChanged.Clear();
	OnTransitionPhaseChanged.Clear();
	OnEndingPresented.Clear();
	OnEndingClosed.Clear();
	OnFlowResetRequested.Clear();

	Super::Deinitialize();
}

bool UMiniGameFlowSubsystem::RequestExecuteQuest(const FGameplayTag& QuestTag)
{
	FMiniPendingFlowRequest Request;
	Request.RequestType = EMiniFlowRequestType::ExecuteQuest;
	Request.QuestTag = QuestTag;
	return BeginFlowRequest(Request);
}

bool UMiniGameFlowSubsystem::RequestRestToNextPeriod()
{
	return BeginFlowRequest({EMiniFlowRequestType::RestToNextPeriod});
}

bool UMiniGameFlowSubsystem::RequestAdvanceHours(int32 DeltaHours)
{
	return BeginFlowRequest({EMiniFlowRequestType::AdvanceHours, {}, DeltaHours});
}

bool UMiniGameFlowSubsystem::RequestTriggerFestivalEnding()
{
	return BeginFlowRequest({EMiniFlowRequestType::TriggerEnding});
}

bool UMiniGameFlowSubsystem::RequestResetGame(bool bUseFadeTransition)
{
	return BeginFlowRequest({EMiniFlowRequestType::ResetGame, {}, 0, bUseFadeTransition});
}

bool UMiniGameFlowSubsystem::DebugRefreshWorld()
{
	if (IsBusy() || PendingRequest.RequestType != EMiniFlowRequestType::None)
	{
		return false;
	}

	UMiniWorldDirectorSubsystem* WorldDirector = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>();
	return IsConfigured(WorldDirector) && WorldDirector->RefreshWorldPresentation(EMiniWorldRefreshReason::DebugRefresh);
}

bool UMiniGameFlowSubsystem::DebugTriggerEnding(bool bUseFadeTransition)
{
	return BeginFlowRequest({EMiniFlowRequestType::TriggerEnding, {}, 0, bUseFadeTransition, true});
}

void UMiniGameFlowSubsystem::AddInputLock(EMiniInputLockReason Reason)
{
	InputLockMask |= static_cast<uint8>(Reason);
	ApplyInputLockToController();
}

void UMiniGameFlowSubsystem::RemoveInputLock(EMiniInputLockReason Reason)
{
	InputLockMask &= ~static_cast<uint8>(Reason);
	ApplyInputLockToController();
}

bool UMiniGameFlowSubsystem::GetLastEndingResult(FMiniEndingResult& OutResult) const
{
	if (!bHasEndingResult)
	{
		return false;
	}

	OutResult = LastEndingResult;
	return true;
}

bool UMiniGameFlowSubsystem::CanBeginRequest(EMiniFlowRequestType RequestType) const
{
	return PendingRequest.RequestType == EMiniFlowRequestType::None
		&& (CurrentState == EMiniFlowState::FreePlay
			|| (CurrentState == EMiniFlowState::EndingScreen && RequestType == EMiniFlowRequestType::ResetGame));
}

bool UMiniGameFlowSubsystem::ValidateRequest(const FMiniPendingFlowRequest& Request) const
{
	if (!FlowConfig)
	{
		UE_LOG(LogMiniFlow, Error, TEXT("Cannot start game flow without a valid flow config."));
		return false;
	}

	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UMiniTimeSubsystem* Time = UGameInstance::GetSubsystem<UMiniTimeSubsystem>(GameInstance);
	const UMiniQuestSubsystem* Quest = UGameInstance::GetSubsystem<UMiniQuestSubsystem>(GameInstance);
	if (!IsConfigured(Quest))
	{
		return false;
	}

	if (Request.RequestType == EMiniFlowRequestType::TriggerEnding)
	{
		return Request.bIgnoreFinalNightCheck || (IsConfigured(Time) && Time->IsFinalFestivalNight());
	}

	if (!IsConfigured(Time) || !IsConfigured(GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>()))
	{
		return false;
	}

	switch (Request.RequestType)
	{
	case EMiniFlowRequestType::ExecuteQuest:
	{
		const FMiniQuestDefinition* Definition = Quest->GetQuestDefinition(Request.QuestTag);
		return Definition && Definition->ExecutionCostHours > 0 && Quest->CanCompleteQuest(Request.QuestTag);
	}
	case EMiniFlowRequestType::RestToNextPeriod:
		return Time->CalculateRestPreview().bCanRest;
	case EMiniFlowRequestType::AdvanceHours:
		return Request.DeltaHours > 0;
	case EMiniFlowRequestType::ResetGame:
		return true;
	default:
		return false;
	}
}

bool UMiniGameFlowSubsystem::BeginFlowRequest(const FMiniPendingFlowRequest& Request)
{
	if (!CanBeginRequest(Request.RequestType) || !ValidateRequest(Request))
	{
		return false;
	}

	ClearTransitionTimer();
	PendingRequest = Request;
	if (Request.RequestType == EMiniFlowRequestType::ExecuteQuest)
	{
		const UMiniQuestSubsystem* Quest = GetWorld()->GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>();
		PendingRequest.DeltaHours = Quest->GetQuestDefinition(Request.QuestTag)->ExecutionCostHours;
	}
	AddInputLock(EMiniInputLockReason::Transition);

	const float Duration = FlowConfig->TransitionTiming.FadeOutDuration;
	if (CurrentState == EMiniFlowState::EndingScreen || !Request.bUseFadeTransition || Duration <= 0.0f)
	{
		HandleFadeOutFinished();
	}
	else
	{
		SetFlowState(EMiniFlowState::FadingOut);
		OnTransitionPhaseChanged.Broadcast({EMiniTransitionPhase::FadeOut, Request.RequestType, Duration});
		GetWorld()->GetTimerManager().SetTimer(TransitionTimerHandle, this, &ThisClass::HandleFadeOutFinished, Duration);
	}

	return true;
}

void UMiniGameFlowSubsystem::HandleFadeOutFinished()
{
	SetFlowState(EMiniFlowState::BlackHoldSettling);
	const float Duration = PendingRequest.bUseFadeTransition ? FlowConfig->TransitionTiming.BlackHoldDuration : 0.0f;
	OnTransitionPhaseChanged.Broadcast({EMiniTransitionPhase::BlackHold, PendingRequest.RequestType, Duration});

	if (!ExecuteBlackWindowSettlement())
	{
		UE_LOG(LogMiniFlow, Error, TEXT("Game flow request %d failed during black window settlement."),
			static_cast<int32>(PendingRequest.RequestType));
		HandleBlackHoldFinished();
		return;
	}

	if (Duration > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(TransitionTimerHandle, this, &ThisClass::HandleBlackHoldFinished, Duration);
	}
	else
	{
		HandleBlackHoldFinished();
	}
}

bool UMiniGameFlowSubsystem::ExecuteBlackWindowSettlement()
{
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World->GetGameInstance();
	UMiniTimeSubsystem* Time = GameInstance->GetSubsystem<UMiniTimeSubsystem>();
	UMiniQuestSubsystem* Quest = GameInstance->GetSubsystem<UMiniQuestSubsystem>();
	UMiniWorldDirectorSubsystem* WorldDirector = World->GetSubsystem<UMiniWorldDirectorSubsystem>();

	switch (PendingRequest.RequestType)
	{
	case EMiniFlowRequestType::ExecuteQuest:
		return Quest->CompleteQuest(PendingRequest.QuestTag)
			&& Time->AdvanceHours(PendingRequest.DeltaHours)
			&& WorldDirector->RefreshWorldPresentation(EMiniWorldRefreshReason::FlowTransition);
	case EMiniFlowRequestType::RestToNextPeriod:
		return Time->RestToNextPeriod()
			&& WorldDirector->RefreshWorldPresentation(EMiniWorldRefreshReason::FlowTransition);
	case EMiniFlowRequestType::AdvanceHours:
		return Time->AdvanceHours(PendingRequest.DeltaHours)
			&& WorldDirector->RefreshWorldPresentation(EMiniWorldRefreshReason::FlowTransition);
	case EMiniFlowRequestType::TriggerEnding:
		if (!PendingRequest.bIgnoreFinalNightCheck && !Time->IsFinalFestivalNight())
		{
			return false;
		}
		bHasEndingResult = FlowConfig->ResolveEnding(Quest->GetCompletedKeyQuestCount(), Quest->GetTotalKeyQuestCount(), LastEndingResult);
		return bHasEndingResult;
	case EMiniFlowRequestType::ResetGame:
		return ResetGame(*Time, *Quest) && WorldDirector->RefreshWorldPresentation(EMiniWorldRefreshReason::Reset);
	default:
		return false;
	}
}

void UMiniGameFlowSubsystem::HandleBlackHoldFinished()
{
	if (PendingRequest.RequestType == EMiniFlowRequestType::TriggerEnding && bHasEndingResult)
	{
		AddInputLock(EMiniInputLockReason::EndingScreen);
		RemoveInputLock(EMiniInputLockReason::Transition);
		SetFlowState(EMiniFlowState::EndingScreen);
		OnEndingPresented.Broadcast(LastEndingResult);
		PendingRequest = {};
		return;
	}

	if (PendingRequest.RequestType == EMiniFlowRequestType::ResetGame && bHasEndingResult)
	{
		RemoveInputLock(EMiniInputLockReason::Transition);
		SetFlowState(EMiniFlowState::EndingScreen);
		PendingRequest = {};
		return;
	}

	const float Duration = FlowConfig->TransitionTiming.FadeInDuration;
	if (PendingRequest.bUseFadeTransition && Duration > 0.0f)
	{
		SetFlowState(EMiniFlowState::FadingIn);
		OnTransitionPhaseChanged.Broadcast({EMiniTransitionPhase::FadeIn, PendingRequest.RequestType, Duration});
		GetWorld()->GetTimerManager().SetTimer(TransitionTimerHandle, this, &ThisClass::HandleFadeInFinished, Duration);
	}
	else
	{
		HandleFadeInFinished();
	}
}

void UMiniGameFlowSubsystem::HandleFadeInFinished()
{
	ClearTransitionTimer();
	RemoveInputLock(EMiniInputLockReason::Transition);
	SetFlowState(EMiniFlowState::FreePlay);
	const EMiniFlowRequestType FinishedRequest = PendingRequest.RequestType;
	PendingRequest = {};
	OnTransitionPhaseChanged.Broadcast({EMiniTransitionPhase::Finished, FinishedRequest, 0.0f});
}

bool UMiniGameFlowSubsystem::ResetGame(UMiniTimeSubsystem& Time, UMiniQuestSubsystem& Quest)
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World->GetFirstPlayerController();
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	AGameModeBase* GameMode = World->GetAuthGameMode();
	const AActor* Start = Controller && GameMode ? GameMode->FindPlayerStart(Controller) : nullptr;
	const APlayerStart* PlayerStart = Cast<APlayerStart>(Start);
	if (!Pawn || !PlayerStart)
	{
		UE_LOG(LogMiniFlow, Error, TEXT("Reset requires a pawn and PlayerStart (controller: %s, pawn: %s, start: %s)."),
			*GetNameSafe(Controller), *GetNameSafe(Pawn), *GetNameSafe(Start));
		ensureMsgf(false, TEXT("Check the active player, game mode and PlayerStart in the current level."));
		return false;
	}

	OnFlowResetRequested.Broadcast();
	RemoveInputLock(EMiniInputLockReason::Dialogue);
	if (bHasEndingResult)
	{
		OnEndingClosed.Broadcast();
		RemoveInputLock(EMiniInputLockReason::EndingScreen);
		LastEndingResult = {};
		bHasEndingResult = false;
	}

	if (!Time.ResetTime() || !Quest.ResetQuests())
	{
		return false;
	}

	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
	}

	const FRotator SpawnRotation = PlayerStart->GetActorRotation();
	if (!Pawn->TeleportTo(PlayerStart->GetActorLocation(), SpawnRotation, false, true))
	{
		UE_LOG(LogMiniFlow, Error, TEXT("Failed to reset %s to %s."), *GetNameSafe(Pawn), *GetNameSafe(PlayerStart));
		ensureMsgf(false, TEXT("The player pawn could not be moved to its PlayerStart."));
		return false;
	}

	Controller->SetControlRotation(SpawnRotation);
	return true;
}

void UMiniGameFlowSubsystem::ApplyInputLockToController()
{
	APlayerController* DesiredController = IsGameplayInputLocked() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (LockedController.Get() == DesiredController)
	{
		return;
	}

	if (APlayerController* PreviousController = LockedController.Get())
	{
		PreviousController->SetIgnoreMoveInput(false);
		PreviousController->SetIgnoreLookInput(false);
	}

	LockedController = DesiredController;
	if (DesiredController)
	{
		DesiredController->SetIgnoreMoveInput(true);
		DesiredController->SetIgnoreLookInput(true);
	}
}

void UMiniGameFlowSubsystem::SetFlowState(EMiniFlowState NewState)
{
	if (CurrentState != NewState)
	{
		const EMiniFlowState PreviousState = CurrentState;
		CurrentState = NewState;
		OnFlowStateChanged.Broadcast(PreviousState, NewState);
	}
}

void UMiniGameFlowSubsystem::ClearTransitionTimer()
{
	GetWorld()->GetTimerManager().ClearTimer(TransitionTimerHandle);
}
