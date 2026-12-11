#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/Flow/MiniFlowConfig.h"
#include "Data/Flow/MiniFlowSettings.h"
#include "Data/Interaction/MiniDialogueConfig.h"
#include "Data/Interaction/MiniDialogueSettings.h"
#include "Data/MiniGameplayTags.h"
#include "Data/World/MiniWorldDirectorConfig.h"
#include "Data/World/MiniWorldDirectorSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "Component/Interaction/MiniInteractableComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/ScopeExit.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Interaction/MiniDialogueEvaluator.h"
#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"

namespace MiniDialogueTests
{
	using namespace MiniGameplayTags;
	using EType = EMiniInteractableType;
	using EAction = EMiniDialogueOptionAction;

	const FMiniDialogueResolvedOption* FindAction(const FMiniActiveDialogueView& View, EAction Action)
	{
		return View.Options.FindByPredicate([Action](const FMiniDialogueResolvedOption& Option)
		{
			return Option.ActionType == Action;
		});
	}

	AActor* AddTarget(UWorld& World, EType Type, const FGameplayTag& Tag)
	{
		AActor* Actor = World.SpawnActor<AActor>();
		UMiniInteractableComponent* Target = NewObject<UMiniInteractableComponent>(Actor);
		Target->TargetTag = Tag;
		Target->InteractableType = Type;
		Actor->AddInstanceComponent(Target);
		Target->RegisterComponent();
		return Actor;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniDialogueEvaluatorTest, "Mini.Interaction.Dialogue.Evaluator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniDialogueEvaluatorTest::RunTest(const FString& Parameters)
{
	using namespace MiniDialogueTests;
	using EPriority = EMiniDialogueRulePriority;
	using EState = EMiniQuestState;
	UMiniDialogueConfig* Config = NewObject<UMiniDialogueConfig>();
	Config->InteractableMetas.Add({NPC_LaoTie, FText::FromString(TEXT("NPC")), FText::GetEmpty()});
	FMiniDialogueEntry Base;
	Base.TargetTag = NPC_LaoTie;
	Base.EntryId = TEXT("Base");
	Config->DialogueEntries.Add(Base);

	FMiniDialogueEntry Rain = Base;
	Rain.EntryId = TEXT("Rain");
	Rain.Priority = EPriority::WeatherOverride;
	Rain.Condition.WorldCondition.RequiredWeatherTags.AddTag(Time_Weather_Rainy);
	Config->DialogueEntries.Add(Rain);

	FMiniDialogueEntry Causal = Base;
	Causal.EntryId = TEXT("Causal");
	Causal.Priority = EPriority::QuestOrCausalOverride;
	Causal.Condition.WorldCondition.RequiredCausalTags.AddTag(Causal_StreetLampRepaired);
	Config->DialogueEntries.Add(Causal);

	FMiniDialogueEntry Event = Base;
	Event.EntryId = TEXT("Event");
	Event.Priority = EPriority::SpecificEvent;
	Event.Condition = Causal.Condition;
	Event.Condition.QuestRequirements.Add({Quest_RepairStreetLamp, {EState::Completed}});
	Event.Condition.WorldCondition.MinDay = 1;
	Event.Condition.WorldCondition.MaxDay = 3;
	Config->DialogueEntries.Add(Event);

	FMiniDialogueEntry Narrow = Event;
	Narrow.EntryId = TEXT("Narrow");
	Narrow.Condition.WorldCondition.MinDay = Narrow.Condition.WorldCondition.MaxDay = 2;
	Config->DialogueEntries.Add(Narrow);
	Config->DialogueEntries.Add(Event);
	Config->DialogueEntries.Last().EntryId = TEXT("WideLater");
	Config->DialogueEntries.Add(Narrow);
	Config->DialogueEntries.Last().EntryId = TEXT("NarrowLater");

	FDataValidationContext Validation;
	TestEqual(TEXT("Unique entries are valid"), Config->IsDataValid(Validation), EDataValidationResult::Valid);
	Config->DialogueEntries.Last().Options.Add({FText::FromString(TEXT("Loop")), EAction::GoToEntry, {}, TEXT("NarrowLater")});
	FDataValidationContext Invalid;
	TestEqual(TEXT("Self-linked entry is invalid"), Config->IsDataValid(Invalid), EDataValidationResult::Invalid);
	Config->DialogueEntries.Last().Options.Reset();

	FMiniDialogueEvalContext Context;
	Context.WorldContext.Day = 2;
	const auto EntryId = [&]()
	{
		return FMiniDialogueEvaluator::SelectBestEntry(*Config, NPC_LaoTie, Context)->EntryId;
	};
	TestEqual(TEXT("Default entry matches"), EntryId(), FName(TEXT("Base")));
	Context.WorldContext.WeatherTag = Time_Weather_Rainy;
	TestEqual(TEXT("Weather replaces default"), EntryId(), FName(TEXT("Rain")));
	Context.WorldContext.ActiveCausalTags.AddTag(Causal_StreetLampRepaired);
	TestEqual(TEXT("Causal replaces weather"), EntryId(), FName(TEXT("Causal")));
	Context.QuestStates.Add(Quest_RepairStreetLamp, EState::Completed);
	TestEqual(TEXT("Narrow range and later tie win"), EntryId(), FName(TEXT("NarrowLater")));
	Context.WorldContext.Day = 3;
	TestEqual(TEXT("Specific event outranks causal"), EntryId(), FName(TEXT("WideLater")));

	FMiniQuestDefinition Quest;
	Quest.ExecutionCostHours = 2;
	Quest.DisplayName = FText::FromString(TEXT("Repair lamp"));
	Context.QuestDefinitions.Add(Quest_RepairStreetLamp, Quest);
	Context.AcceptableQuestTags.Add(Quest_RepairStreetLamp);
	Context.QuestStates[Quest_RepairStreetLamp] = EState::NotAccepted;
	FMiniActiveDialogueView View;
	FMiniDialogueEvaluator::BuildDialogueView(*Config, EType::Npc, NPC_LaoTie, &Causal, Context, View);
	const FMiniDialogueResolvedOption* Accept = FindAction(View, EAction::AcceptQuest);
	if (TestNotNull(TEXT("Fallback adds uncovered acceptance"), Accept))
	{
		TestEqual(TEXT("Acceptance costs zero"), Accept->CostHours, 0);
	}

	Context.BoundObjectQuestTag = Quest_RepairStreetLamp;
	for (EState State : {EState::NotAccepted, EState::Accepted, EState::Expired, EState::Completed})
	{
		Context.QuestStates[Quest_RepairStreetLamp] = State;
		Context.bCanCompleteBoundQuest = State == EState::Accepted;
		FMiniDialogueEvaluator::BuildDialogueView(*Config, EType::QuestObject, Interactable_BrokenStreetLamp, nullptr, Context, View);
		const FMiniDialogueResolvedOption* Execute = FindAction(View, EAction::ExecuteQuest);
		TestEqual(TEXT("Execution available only after acceptance"), Execute != nullptr, State == EState::Accepted);
		if (Execute)
		{
			TestEqual(TEXT("Execution cost comes from quest"), Execute->CostHours, Quest.ExecutionCostHours);
		}
		TestNotNull(TEXT("Observation can be closed"), FindAction(View, EAction::Close));
		TestEqual(TEXT("State condition matches only completed"), FMiniDialogueEvaluator::MatchesCondition(Event.Condition, Context),
			State == EState::Completed);
	}

	Context.RestPreview.bCanRest = true;
	Context.RestPreview.CostHours = 4;
	FMiniDialogueEvaluator::BuildDialogueView(*Config, EType::Bed, Interactable_Bed, nullptr, Context, View);
	if (const FMiniDialogueResolvedOption* Rest = FindAction(View, EAction::RestToNextPeriod);
		TestNotNull(TEXT("Bed offers rest"), Rest))
	{
		TestEqual(TEXT("Rest uses current preview"), Rest->CostHours, 4);
	}
	TestTrue(TEXT("Festival is hidden outside final night"),
		FMiniDialogueEvaluator::BuildInteractionPrompt(*Config, EType::FestivalPoint, Interactable_FestivalPoint, Context).IsEmpty());
	Context.bIsFinalFestivalNight = true;
	FMiniDialogueEvaluator::BuildDialogueView(*Config, EType::Bed, Interactable_Bed, nullptr, Context, View);
	TestNull(TEXT("Bed cannot advance on festival night"), FindAction(View, EAction::RestToNextPeriod));
	FMiniDialogueEvaluator::BuildDialogueView(*Config, EType::FestivalPoint, Interactable_FestivalPoint, nullptr, Context, View);
	TestNotNull(TEXT("Festival offers ending"), FindAction(View, EAction::TriggerFestivalEnding));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniInteractionLifecycleTest, "Mini.Interaction.Dialogue.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniInteractionLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace MiniDialogueTests;
	UMiniWorldDirectorSettings* WorldSettings = GetMutableDefault<UMiniWorldDirectorSettings>();
	UMiniFlowSettings* FlowSettings = GetMutableDefault<UMiniFlowSettings>();
	UMiniDialogueSettings* DialogueSettings = GetMutableDefault<UMiniDialogueSettings>();
	UMiniWorldDirectorConfig* WorldConfig = DuplicateObject(WorldSettings->WorldDirectorConfig.LoadSynchronous(), GetTransientPackage());
	UMiniFlowConfig* FlowConfig = DuplicateObject(FlowSettings->FlowConfig.LoadSynchronous(), GetTransientPackage());
	UMiniDialogueConfig* DialogueConfig = DuplicateObject(DialogueSettings->DialogueConfig.LoadSynchronous(), GetTransientPackage());
	if (!TestNotNull(TEXT("World config exists"), WorldConfig) || !TestNotNull(TEXT("Flow config exists"), FlowConfig)
		|| !TestNotNull(TEXT("Dialogue config exists"), DialogueConfig))
	{
		return false;
	}
	for (FMiniNpcScheduleDefinition& Npc : WorldConfig->NpcSchedules)
	{
		Npc.Rules.Reset();
	}
	FlowConfig->TransitionTiming = {0.0f, 0.0f, 0.0f};

	FMiniDialogueEntry Entry;
	Entry.TargetTag = Interactable_NoticeBoard;
	Entry.EntryId = TEXT("TestNoticeStart");
	Entry.Priority = EMiniDialogueRulePriority::SpecificEvent;
	Entry.Options.Add({FText::FromString(TEXT("Read more")), EAction::GoToEntry, {}, TEXT("TestNoticeSecond")});
	DialogueConfig->DialogueEntries.Add(Entry);
	Entry.EntryId = TEXT("TestNoticeSecond");
	Entry.bEntryPoint = false;
	Entry.Options[0].NextEntryId = TEXT("TestNoticeThird");
	DialogueConfig->DialogueEntries.Add(Entry);
	Entry.EntryId = TEXT("TestNoticeThird");
	Entry.Options.Reset();
	DialogueConfig->DialogueEntries.Add(Entry);

	TGuardValue WorldSetting(WorldSettings->WorldDirectorConfig, TSoftObjectPtr<UMiniWorldDirectorConfig>(WorldConfig));
	TGuardValue FlowSetting(FlowSettings->FlowConfig, TSoftObjectPtr<UMiniFlowConfig>(FlowConfig));
	TGuardValue DialogueSetting(DialogueSettings->DialogueConfig, TSoftObjectPtr<UMiniDialogueConfig>(DialogueConfig));

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		World->DestroyWorld(false);
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
	};

	FURL GameURL;
	GameURL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
	if (!TestTrue(TEXT("Create game mode"), World->SetGameMode(GameURL)))
	{
		return false;
	}
	World->InitializeActorsForPlay(GameURL);
	APlayerStart* Start = World->SpawnActor<APlayerStart>(FVector(100.0, 200.0, 300.0), FRotator::ZeroRotator);
	APlayerController* Player = World->SpawnActor<APlayerController>();
	Player->Possess(World->SpawnActor<ACharacter>());
	Player->StartSpot = Start;
	AddTarget(*World, EType::Npc, NPC_LaoTie);
	AddTarget(*World, EType::QuestObject, Interactable_BrokenStreetLamp);
	AddTarget(*World, EType::Bed, Interactable_Bed);
	AddTarget(*World, EType::FestivalPoint, Interactable_FestivalPoint);
	AActor* Notice = AddTarget(*World, EType::NoticeBoard, Interactable_NoticeBoard);
	World->BeginPlay();

	UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
	UMiniInteractionSubsystem* Interaction = World->GetSubsystem<UMiniInteractionSubsystem>();
	UMiniQuestSubsystem* Quest = GameInstance->GetSubsystem<UMiniQuestSubsystem>();
	UMiniTimeSubsystem* Time = GameInstance->GetSubsystem<UMiniTimeSubsystem>();
	FMiniActiveDialogueView View;
	const auto Pick = [&](EAction Action)
	{
		if (!Interaction->GetActiveDialogueView(View))
		{
			return false;
		}
		const FMiniDialogueResolvedOption* Option = FindAction(View, Action);
		return Option && Interaction->SelectOption(Option->OptionIndex);
	};

	TestFalse(TEXT("Festival entry is unavailable by day"),
		Interaction->TryBeginInteractionByTag(EType::FestivalPoint, Interactable_FestivalPoint));
	TestTrue(TEXT("Open NPC dialogue"), Interaction->TryBeginInteractionByTag(EType::Npc, NPC_LaoTie));
	TestTrue(TEXT("Dialogue locks movement and look"), Player->IsMoveInputIgnored() && Player->IsLookInputIgnored());
	TestFalse(TEXT("Invalid option leaves dialogue open"), Interaction->SelectOption(INDEX_NONE));
	TestTrue(TEXT("Accept quest"), Pick(EAction::AcceptQuest));
	TestEqual(TEXT("Quest accepted"), Quest->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::Accepted);
	TestEqual(TEXT("Acceptance leaves time unchanged"), Time->GetCurrentHour(), 6);
	TestEqual(TEXT("Acceptance does not start flow"), Flow->GetCurrentState(), EMiniFlowState::FreePlay);
	Interaction->CloseDialogue();

	TestTrue(TEXT("Reopen NPC"), Interaction->TryBeginInteractionByTag(EType::Npc, NPC_LaoTie));
	Interaction->GetActiveDialogueView(View);
	TestNull(TEXT("Quest cannot be accepted twice"), FindAction(View, EAction::AcceptQuest));
	Interaction->CloseDialogue();
	TestFalse(TEXT("Closing releases dialogue lock"), Flow->IsGameplayInputLocked());

	TestTrue(TEXT("Open execution object"), Interaction->TryBeginInteractionByTag(EType::QuestObject, Interactable_BrokenStreetLamp));
	const int32 Cost = Quest->GetQuestDefinition(Quest_RepairStreetLamp)->ExecutionCostHours;
	TestTrue(TEXT("Confirm execution"), Pick(EAction::ExecuteQuest));
	TestEqual(TEXT("Flow marks quest completed"), Quest->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::Completed);
	TestEqual(TEXT("Flow advances by task cost"), Time->GetCurrentHour(), 6 + Cost);
	TestFalse(TEXT("Handoff leaves no dialogue lock"), Interaction->IsDialogueActive() || Flow->IsGameplayInputLocked());

	TestTrue(TEXT("Open notice"), Interaction->TryBeginInteractionByTag(EType::NoticeBoard, Interactable_NoticeBoard));
	TestTrue(TEXT("Follow notice link"), Pick(EAction::GoToEntry));
	TestTrue(TEXT("Follow second notice link"), Pick(EAction::GoToEntry));
	Interaction->GetActiveDialogueView(View);
	TestEqual(TEXT("Third entry displayed"), View.EntryId, FName(TEXT("TestNoticeThird")));
	Notice->Destroy();
	TestFalse(TEXT("Destroying target releases lock"), Interaction->IsDialogueActive() || Flow->IsGameplayInputLocked());

	TestTrue(TEXT("Open bed before debug refresh"), Interaction->TryBeginInteractionByTag(EType::Bed, Interactable_Bed));
	TestTrue(TEXT("Refresh from debug"), Flow->DebugRefreshWorld());
	TestFalse(TEXT("Debug refresh clears dialogue and lock"), Interaction->IsDialogueActive() || Flow->IsGameplayInputLocked());

	TestTrue(TEXT("Open bed before debug ending"), Interaction->TryBeginInteractionByTag(EType::Bed, Interactable_Bed));
	TestTrue(TEXT("Trigger debug ending"), Flow->DebugTriggerEnding());
	TestFalse(TEXT("Ending clears dialogue"), Interaction->IsDialogueActive());
	TestTrue(TEXT("Ending still locks gameplay"), Flow->IsGameplayInputLocked());
	TestTrue(TEXT("Restart from ending"), Flow->RequestResetGame(false));
	TestFalse(TEXT("Restart leaves no dialogue lock"), Flow->IsGameplayInputLocked());
	TestTrue(TEXT("Open bed before free play reset"), Interaction->TryBeginInteractionByTag(EType::Bed, Interactable_Bed));
	TestTrue(TEXT("Reset from active dialogue"), Flow->RequestResetGame(false));
	TestFalse(TEXT("Reset clears dialogue and lock"), Interaction->IsDialogueActive() || Flow->IsGameplayInputLocked());
	return true;
}

#endif
