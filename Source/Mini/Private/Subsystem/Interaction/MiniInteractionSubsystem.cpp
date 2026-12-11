#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Data/Interaction/MiniDialogueConfig.h"
#include "Data/Interaction/MiniDialogueSettings.h"
#include "Data/MiniGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Component/Interaction/MiniInteractableComponent.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Interaction/MiniDialogueEvaluator.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

DEFINE_LOG_CATEGORY(LogMiniInteraction);

bool UMiniInteractionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE)
		&& Super::ShouldCreateSubsystem(Outer);
}

void UMiniInteractionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMiniGameFlowSubsystem>();
	const UMiniDialogueSettings* Settings = GetDefault<UMiniDialogueSettings>();
	const UMiniDialogueConfig* Config = Settings->DialogueConfig.LoadSynchronous();
	if (Config && Config->HasValidDefinitions())
	{
		DialogueConfig = Config;
	}
	else
	{
		UE_LOG(LogMiniInteraction, Error, TEXT("Missing or invalid dialogue config: %s."), *Settings->DialogueConfig.ToString());
	}
}

void UMiniInteractionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UMiniGameFlowSubsystem* Flow = InWorld.GetSubsystem<UMiniGameFlowSubsystem>();
	FlowResetHandle = Flow->OnFlowResetRequested.AddUObject(this, &ThisClass::HandleFlowResetRequested);
	TransitionPhaseHandle = Flow->OnTransitionPhaseChanged.AddUObject(this, &ThisClass::HandleTransitionPhaseChanged);
	WorldRefreshedHandle = InWorld.GetSubsystem<UMiniWorldDirectorSubsystem>()->OnWorldPresentationRefreshed.AddUObject(
		this, &ThisClass::HandleWorldRefreshed);
}

void UMiniInteractionSubsystem::Deinitialize()
{
	CloseDialogue(EMiniDialogueCloseReason::TargetInvalidated);
	if (UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>())
	{
		Flow->OnFlowResetRequested.Remove(FlowResetHandle);
		Flow->OnTransitionPhaseChanged.Remove(TransitionPhaseHandle);
	}
	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->OnWorldPresentationRefreshed.Remove(WorldRefreshedHandle);
	}

	OnDialogueOpened.Clear();
	OnDialogueUpdated.Clear();
	OnDialogueClosed.Clear();
	RegisteredInteractables.Reset();
	DialogueConfig = nullptr;
	Super::Deinitialize();
}

void UMiniInteractionSubsystem::RegisterInteractable(UMiniInteractableComponent* Component)
{
	RegisteredInteractables.AddUnique(Component);
}

void UMiniInteractionSubsystem::UnregisterInteractable(UMiniInteractableComponent* Component)
{
	RegisteredInteractables.Remove(Component);
	if (ActiveTargetComponent == Component)
	{
		CloseDialogue(EMiniDialogueCloseReason::TargetInvalidated);
	}
}

UMiniInteractableComponent* UMiniInteractionSubsystem::FindBestInteractable(const FVector& PlayerLocation, FText& OutPrompt) const
{
	OutPrompt = FText::GetEmpty();
	UMiniInteractableComponent* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();

	for (const TWeakObjectPtr<UMiniInteractableComponent>& Registered : RegisteredInteractables)
	{
		UMiniInteractableComponent* Component = Registered.Get();
		if (!Component || !Component->IsInRange(PlayerLocation))
		{
			continue;
		}

		const double Distance = FVector::DistSquared2D(PlayerLocation, Component->GetOwner()->GetActorLocation());
		FText Prompt;
		if (Distance < BestDistance && CanInteractWith(*Component, &Prompt))
		{
			Best = Component;
			BestDistance = Distance;
			OutPrompt = MoveTemp(Prompt);
		}
	}
	return Best;
}

bool UMiniInteractionSubsystem::CanInteractWith(const UMiniInteractableComponent& Component, FText* OutPrompt) const
{
	FMiniDialogueEvalContext Context;
	if (OutPrompt)
	{
		*OutPrompt = FText::GetEmpty();
	}
	if (!DialogueConfig || !Component.IsTargetAvailable() || !BuildEvalContext(Component, Context))
	{
		return false;
	}

	FText Prompt = FMiniDialogueEvaluator::BuildInteractionPrompt(*DialogueConfig, Component.GetInteractableTypeTag(),
		Component.GetTargetTag(), Context);
	const bool bAvailable = !Prompt.IsEmpty();
	if (OutPrompt)
	{
		*OutPrompt = MoveTemp(Prompt);
	}
	return bAvailable;
}

bool UMiniInteractionSubsystem::TryBeginInteraction(UMiniInteractableComponent* TargetComponent)
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	return Pawn && IsValid(TargetComponent) && TargetComponent->IsInRange(Pawn->GetActorLocation())
		&& OpenDialogue(*TargetComponent);
}

bool UMiniInteractionSubsystem::TryBeginInteractionByTag(const FGameplayTag& InteractableTypeTag,
	const FGameplayTag& TargetTag)
{
	for (const TWeakObjectPtr<UMiniInteractableComponent>& Registered : RegisteredInteractables)
	{
		UMiniInteractableComponent* Target = Registered.Get();
		if (Target && Target->GetInteractableTypeTag().MatchesTag(InteractableTypeTag)
			&& Target->GetTargetTag() == TargetTag && OpenDialogue(*Target))
		{
			return true;
		}
	}
	return false;
}

bool UMiniInteractionSubsystem::OpenDialogue(UMiniInteractableComponent& Target)
{
	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (!DialogueConfig || bDialogueActive || Flow->IsBusy() || Flow->IsGameplayInputLocked()
		|| !RegisteredInteractables.Contains(&Target) || !Target.IsTargetAvailable())
	{
		return false;
	}

	FMiniDialogueEvalContext Context;
	if (!BuildEvalContext(Target, Context))
	{
		return false;
	}

	const FGameplayTag& Tag = Target.GetTargetTag();
	const FMiniDialogueEntry* Entry = FMiniDialogueEvaluator::SelectBestEntry(*DialogueConfig, Tag, Context);
	FMiniActiveDialogueView View;
	if (!FMiniDialogueEvaluator::BuildDialogueView(*DialogueConfig, Target.GetInteractableTypeTag(), Tag, Entry,
		Context, View))
	{
		return false;
	}

	bDialogueActive = true;
	ActiveTargetComponent = &Target;
	ActiveDialogueView = View;
	Flow->AddInputLock(EMiniInputLockReason::Dialogue);
	OnDialogueOpened.Broadcast(View);
	return true;
}

bool UMiniInteractionSubsystem::SelectOption(int32 OptionIndex)
{
	if (!bDialogueActive || !ActiveDialogueView.Options.IsValidIndex(OptionIndex))
	{
		return false;
	}

	const FMiniDialogueResolvedOption Option = ActiveDialogueView.Options[OptionIndex];
	using EAction = EMiniDialogueOptionAction;
	if (Option.ActionType == EAction::Close)
	{
		CloseDialogue();
		return true;
	}

	const UMiniInteractableComponent* Target = ActiveTargetComponent.Get();
	FMiniDialogueEvalContext Context;
	if (!Target || !Target->IsTargetAvailable() || !BuildEvalContext(*Target, Context))
	{
		CloseDialogue(EMiniDialogueCloseReason::TargetInvalidated);
		return false;
	}

	const FGameplayTag& Tag = Target->GetTargetTag();
	const FMiniDialogueEntry* Entry = DialogueConfig->FindEntryById(ActiveDialogueView.EntryId);
	if (Entry && !FMiniDialogueEvaluator::MatchesCondition(Entry->Condition, Context))
	{
		Entry = FMiniDialogueEvaluator::SelectBestEntry(*DialogueConfig, Tag, Context);
	}

	FMiniActiveDialogueView View;
	if (!FMiniDialogueEvaluator::BuildDialogueView(*DialogueConfig, Target->GetInteractableTypeTag(), Tag, Entry,
		Context, View))
	{
		CloseDialogue(EMiniDialogueCloseReason::TargetInvalidated);
		return false;
	}
	const FMiniDialogueResolvedOption* Current = View.Options.IsValidIndex(OptionIndex) ? &View.Options[OptionIndex] : nullptr;
	if (!Current || View.EntryId != ActiveDialogueView.EntryId || Current->ActionType != Option.ActionType
		|| Current->TargetQuestTag != Option.TargetQuestTag || Current->NextEntryId != Option.NextEntryId
		|| Current->CostHours != Option.CostHours || !Current->DisplayText.EqualTo(Option.DisplayText))
	{
		ActiveDialogueView = View;
		OnDialogueUpdated.Broadcast(View);
		return false;
	}

	if (Option.ActionType == EAction::GoToEntry)
	{
		return UpdateEntry(Option.NextEntryId);
	}

	if (Option.ActionType == EAction::AcceptQuest)
	{
		UMiniQuestSubsystem* Quest = GetWorld()->GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>();
		if (!Quest->AcceptQuest(Option.TargetQuestTag))
		{
			return false;
		}
		if (bDialogueActive && ActiveTargetComponent.Get() == Target
			&& (Option.NextEntryId.IsNone() || !UpdateEntry(Option.NextEntryId)))
		{
			CloseDialogue();
		}
		return true;
	}

	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	CloseDialogue(EMiniDialogueCloseReason::HandedOffToFlow);
	switch (Option.ActionType)
	{
	case EAction::ExecuteQuest:
		return Flow->RequestExecuteQuest(Option.TargetQuestTag);
	case EAction::RestToNextPeriod:
		return Flow->RequestRestToNextPeriod();
	case EAction::TriggerFestivalEnding:
		return Flow->RequestTriggerFestivalEnding();
	default:
		return false;
	}
}

void UMiniInteractionSubsystem::CloseDialogue(EMiniDialogueCloseReason Reason)
{
	if (!bDialogueActive)
	{
		return;
	}

	bDialogueActive = false;
	ActiveTargetComponent.Reset();
	ActiveDialogueView = {};
	if (UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>())
	{
		Flow->RemoveInputLock(EMiniInputLockReason::Dialogue);
	}
	OnDialogueClosed.Broadcast(Reason);
}

bool UMiniInteractionSubsystem::GetActiveDialogueView(FMiniActiveDialogueView& OutView) const
{
	OutView = ActiveDialogueView;
	return bDialogueActive;
}

bool UMiniInteractionSubsystem::BuildEvalContext(const UMiniInteractableComponent& Target, FMiniDialogueEvalContext& OutContext) const
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UMiniTimeSubsystem* Time = UGameInstance::GetSubsystem<UMiniTimeSubsystem>(GameInstance);
	const UMiniQuestSubsystem* Quest = UGameInstance::GetSubsystem<UMiniQuestSubsystem>(GameInstance);
	if (!Time || !Time->HasValidConfig() || !Quest || !Quest->HasValidConfig())
	{
		return false;
	}

	const FMiniTimeSnapshot TimeSnapshot = Time->GetCurrentTimeSnapshot();
	OutContext.WorldContext = {TimeSnapshot.Day, TimeSnapshot.PeriodTag, TimeSnapshot.WeatherTag, Quest->GetActiveCausalTags()};
	OutContext.DisplayNameOverride = Target.DisplayNameOverride;
	OutContext.RestPreview = Time->CalculateRestPreview();
	OutContext.bIsFinalFestivalNight = Time->IsFinalFestivalNight();

	TArray<FGameplayTag> QuestTags;
	Quest->GetAllQuestTags(QuestTags);
	for (const FGameplayTag& Tag : QuestTags)
	{
		OutContext.QuestStates.Add(Tag, Quest->GetQuestState(Tag));
	}

	const FGameplayTag& TypeTag = Target.GetInteractableTypeTag();
	if (TypeTag.MatchesTag(MiniGameplayTags::Interactable_NPC))
	{
		Quest->GetAcceptableQuestsForNpc(Target.GetTargetTag(), OutContext.AcceptableQuestTags);
		for (const FGameplayTag& Tag : OutContext.AcceptableQuestTags)
		{
			OutContext.QuestDefinitions.Add(Tag, *Quest->GetQuestDefinition(Tag));
		}
	}
	else if (TypeTag.MatchesTag(MiniGameplayTags::Interactable_Object_Quest))
	{
		OutContext.BoundObjectQuestTag = Quest->FindQuestForExecutionObject(Target.GetTargetTag());
		if (const FMiniQuestDefinition* Definition = Quest->GetQuestDefinition(OutContext.BoundObjectQuestTag))
		{
			OutContext.QuestDefinitions.Add(OutContext.BoundObjectQuestTag, *Definition);
			OutContext.bCanCompleteBoundQuest = Quest->CanCompleteQuest(OutContext.BoundObjectQuestTag);
		}
	}
	return true;
}

bool UMiniInteractionSubsystem::UpdateEntry(FName EntryId)
{
	const FMiniDialogueEntry* Entry = DialogueConfig->FindEntryById(EntryId);
	const UMiniInteractableComponent* Target = ActiveTargetComponent.Get();
	FMiniDialogueEvalContext Context;
	if (!Target || !Target->IsTargetAvailable() || !Entry || Entry->TargetTag != Target->GetTargetTag()
		|| !BuildEvalContext(*Target, Context) || !FMiniDialogueEvaluator::MatchesCondition(Entry->Condition, Context))
	{
		return false;
	}

	FMiniActiveDialogueView View;
	if (!FMiniDialogueEvaluator::BuildDialogueView(*DialogueConfig, Target->GetInteractableTypeTag(),
		Target->GetTargetTag(), Entry, Context, View))
	{
		return false;
	}

	ActiveDialogueView = View;
	OnDialogueUpdated.Broadcast(View);
	return true;
}

void UMiniInteractionSubsystem::HandleFlowResetRequested()
{
	CloseDialogue(EMiniDialogueCloseReason::FlowReset);
}

void UMiniInteractionSubsystem::HandleTransitionPhaseChanged(const FMiniTransitionPhaseEvent& Event)
{
	if (Event.Phase == EMiniTransitionPhase::FadeOut || Event.Phase == EMiniTransitionPhase::BlackHold)
	{
		CloseDialogue(Event.RequestType == EMiniFlowRequestType::ResetGame
			? EMiniDialogueCloseReason::FlowReset : EMiniDialogueCloseReason::TransitionStarted);
	}
}

void UMiniInteractionSubsystem::HandleWorldRefreshed(const FMiniWorldRefreshEvent& Event)
{
	if (Event.Reason == EMiniWorldRefreshReason::DebugRefresh || Event.Reason == EMiniWorldRefreshReason::Reset)
	{
		CloseDialogue(EMiniDialogueCloseReason::WorldRefreshed);
	}
}
