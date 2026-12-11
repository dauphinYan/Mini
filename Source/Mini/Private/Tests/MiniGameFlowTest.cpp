#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/Flow/MiniFlowConfig.h"
#include "Data/Flow/MiniFlowSettings.h"
#include "Data/MiniGameplayTags.h"
#include "Data/Quest/MiniQuestConfig.h"
#include "Data/Quest/MiniQuestSettings.h"
#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Data/Time/MiniTimeSettings.h"
#include "Data/World/MiniWorldDirectorConfig.h"
#include "Data/World/MiniWorldDirectorSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/ScopeExit.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

namespace
{
	using namespace MiniGameplayTags;

	UMiniFlowConfig* CreateFlowConfig()
	{
		UMiniFlowConfig* Config = NewObject<UMiniFlowConfig>();
		Config->EndingTiers = {
			{Ending_DimGlow, 0, 1, FText::FromString(TEXT("Dim")), FText::FromString(TEXT("Dim description"))},
			{Ending_WarmTownNight, 2, 2, FText::FromString(TEXT("Warm")), FText::FromString(TEXT("Warm description"))},
			{Ending_RadiantFestival, 3, 3, FText::FromString(TEXT("Radiant")), FText::FromString(TEXT("Radiant description"))}
		};
		return Config;
	}

	EDataValidationResult ValidateConfig(const UMiniFlowConfig& Config)
	{
		FDataValidationContext Context;
		return Config.IsDataValid(Context);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniGameFlowEndingTest, "Mini.GameFlow.Ending",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniGameFlowEndingTest::RunTest(const FString& Parameters)
{
	UMiniFlowConfig* Config = CreateFlowConfig();
	TestEqual(TEXT("Complete tiers validate"), ValidateConfig(*Config), EDataValidationResult::Valid);

	const FGameplayTag ExpectedTags[] = {Ending_DimGlow, Ending_DimGlow, Ending_WarmTownNight, Ending_RadiantFestival};
	for (int32 Count = 0; Count < UE_ARRAY_COUNT(ExpectedTags); ++Count)
	{
		FMiniEndingResult Result;
		TestTrue(TEXT("Count resolves"), Config->ResolveEnding(Count, 3, Result));
		TestEqual(TEXT("Ending tag"), Result.EndingTag, ExpectedTags[Count]);
		TestEqual(TEXT("Completed count"), Result.CompletedKeyQuestCount, Count);
		TestEqual(TEXT("Total count"), Result.TotalKeyQuestCount, 3);
		TestFalse(TEXT("Title is populated"), Result.Title.IsEmpty());
		TestFalse(TEXT("Description is populated"), Result.Description.IsEmpty());
	}

	AddExpectedError(TEXT("Cannot resolve ending"), EAutomationExpectedErrorFlags::Contains, 3);
	FMiniEndingResult Result;
	TestFalse(TEXT("Negative completion count"), Config->ResolveEnding(-1, 3, Result));
	TestFalse(TEXT("Completed more than available"), Config->ResolveEnding(3, 2, Result));
	TestFalse(TEXT("Total outside configured range"), Config->ResolveEnding(3, 4, Result));

	Config->EndingTiers[0].MaxCompletedKeyQuests = 2;
	TestEqual(TEXT("Overlapping intervals fail"), ValidateConfig(*Config), EDataValidationResult::Invalid);
	Config->EndingTiers[0].MaxCompletedKeyQuests = 0;
	TestEqual(TEXT("An uncovered count fails"), ValidateConfig(*Config), EDataValidationResult::Invalid);
	Config->EndingTiers[0].MaxCompletedKeyQuests = 1;
	Config->EndingTiers[0].EndingTag = Ending_WarmTownNight;
	TestEqual(TEXT("Duplicate tags fail"), ValidateConfig(*Config), EDataValidationResult::Invalid);
	Config->EndingTiers[0].EndingTag = Ending_DimGlow;
	Config->TransitionTiming.FadeOutDuration = -1.0f;
	TestEqual(TEXT("Negative timing fails"), ValidateConfig(*Config), EDataValidationResult::Invalid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniGameFlowStateTest, "Mini.GameFlow.State",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniGameFlowStateTest::RunTest(const FString& Parameters)
{
	UMiniFlowConfig* FlowConfig = CreateFlowConfig();
	FlowConfig->TransitionTiming = {0.0f, 0.0f, 0.0f};
	UMiniDailyScheduleConfig* TimeConfig = NewObject<UMiniDailyScheduleConfig>();
	TimeConfig->PeriodDefinitions = {{Time_Period_Morning, 6}, {Time_Period_Afternoon, 12}, {Time_Period_Night, 18}};
	UMiniQuestConfig* QuestConfig = NewObject<UMiniQuestConfig>();
	UMiniWorldDirectorConfig* WorldConfig = NewObject<UMiniWorldDirectorConfig>();
	WorldConfig->EnvironmentPresets.AddDefaulted_GetRef().PresetTag = Env_Preset_MorningSunny;
	WorldConfig->NpcSchedules.AddDefaulted_GetRef().NpcTag = NPC_LaoTie;
	WorldConfig->WorldObjects.AddDefaulted_GetRef().ObjectTag = WorldObject_PlazaStreetLamp;
	for (int32 Day = 1; Day <= 4; ++Day)
	{
		for (const FMiniTimePeriodConfig& Period : TimeConfig->PeriodDefinitions)
		{
			TimeConfig->DaySlots.Add({Day, Period.PeriodTag, Time_Weather_Sunny});
			WorldConfig->EnvironmentSlots.Add({Day, Period.PeriodTag, Env_Preset_MorningSunny});
		}
	}

	for (const FGameplayTag& Tag : {Quest_RepairStreetLamp.GetTag(), Quest_RescueLanterns.GetTag()})
	{
		FMiniQuestDefinition& Quest = QuestConfig->Quests.AddDefaulted_GetRef();
		Quest.QuestTag = Tag;
		Quest.Category = EMiniQuestCategory::KeyPreparation;
		Quest.ValidTimeSlots = {{1, Time_Period_Morning}};
	}

	TGuardValue FlowSetting(GetMutableDefault<UMiniFlowSettings>()->FlowConfig, TSoftObjectPtr<UMiniFlowConfig>(FlowConfig));
	TGuardValue TimeSetting(GetMutableDefault<UMiniTimeSettings>()->DailyScheduleConfig, TSoftObjectPtr<UMiniDailyScheduleConfig>(TimeConfig));
	TGuardValue QuestSetting(GetMutableDefault<UMiniQuestSettings>()->QuestConfig, TSoftObjectPtr<UMiniQuestConfig>(QuestConfig));
	TGuardValue WorldSetting(GetMutableDefault<UMiniWorldDirectorSettings>()->WorldDirectorConfig,
		TSoftObjectPtr<UMiniWorldDirectorConfig>(WorldConfig));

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

	const FVector StartLocation(100.0, 200.0, 300.0);
	const FRotator StartRotation(0.0, 90.0, 0.0);
	APlayerStart* Start = World->SpawnActor<APlayerStart>(StartLocation, StartRotation);
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	const FVector QuestLocation(500.0, 500.0, 500.0);
	ACharacter* Character = World->SpawnActor<ACharacter>(QuestLocation, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Player start"), Start) || !TestNotNull(TEXT("Player controller"), Controller)
		|| !TestNotNull(TEXT("Player pawn"), Character))
	{
		return false;
	}
	Controller->Possess(Character);
	if (!TestTrue(TEXT("Controller possesses the player pawn"), Controller->GetPawn() == Character)
		|| !TestTrue(TEXT("Controller registered with world"), World->GetFirstPlayerController() == Controller))
	{
		return false;
	}
	Controller->StartSpot = Start;

	UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
	UMiniWorldDirectorSubsystem* Director = World->GetSubsystem<UMiniWorldDirectorSubsystem>();
	UMiniTimeSubsystem* Time = GameInstance->GetSubsystem<UMiniTimeSubsystem>();
	UMiniQuestSubsystem* Quests = GameInstance->GetSubsystem<UMiniQuestSubsystem>();
	TArray<EMiniTransitionPhase> Phases;
	Flow->OnTransitionPhaseChanged.AddLambda([&](const FMiniTransitionPhaseEvent& Event)
	{
		Phases.Add(Event.Phase);
		if (Event.Phase == EMiniTransitionPhase::BlackHold && Event.RequestType == EMiniFlowRequestType::ExecuteQuest)
		{
			TestEqual(TEXT("Quest remains accepted when entering black"), Quests->GetQuestState(Quest_RepairStreetLamp),
				EMiniQuestState::Accepted);
			TestEqual(TEXT("Time has not advanced when entering black"), Time->GetCurrentHour(), 11);
			TestTrue(TEXT("Black window ignores movement and look"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());
			TestFalse(TEXT("Reentrant request is rejected"), Flow->RequestAdvanceHours(1));
		}
	});

	TArray<EMiniWorldRefreshReason> Refreshes;
	Director->OnWorldPresentationRefreshed.AddLambda([&](const FMiniWorldRefreshEvent& Event)
	{
		Refreshes.Add(Event.Reason);
		if (Event.Reason == EMiniWorldRefreshReason::FlowTransition)
		{
			TestEqual(TEXT("Refresh observes completed quest"), Quests->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::Completed);
			TestEqual(TEXT("Refresh observes expiration"), Quests->GetQuestState(Quest_RescueLanterns), EMiniQuestState::Expired);
		}
	});

	TestFalse(TEXT("Finale before day four is rejected"), Flow->RequestTriggerFestivalEnding());
	TestFalse(TEXT("Nonpositive duration is rejected"), Flow->RequestAdvanceHours(0));
	TestFalse(TEXT("Unaccepted quest is rejected"), Flow->RequestExecuteQuest(Quest_RepairStreetLamp));
	TestEqual(TEXT("Rejected requests broadcast no phases"), Phases.Num(), 0);
	TestTrue(TEXT("Set pre-transition time"), Time->JumpToTime(1, 11));
	TestTrue(TEXT("Accept quest"), Quests->AcceptQuest(Quest_RepairStreetLamp));
	TestTrue(TEXT("Accept other quest"), Quests->AcceptQuest(Quest_RescueLanterns));
	Flow->AddInputLock(EMiniInputLockReason::Dialogue);
	TestTrue(TEXT("Execute quest"), Flow->RequestExecuteQuest(Quest_RepairStreetLamp));
	TestEqual(TEXT("Advanced to noon"), Time->GetCurrentHour(), 12);
	TestTrue(TEXT("Zero timing phases are black and finished"),
		Phases == TArray<EMiniTransitionPhase>{EMiniTransitionPhase::BlackHold, EMiniTransitionPhase::Finished});
	TestTrue(TEXT("Only one refresh for quest"), Refreshes == TArray<EMiniWorldRefreshReason>{EMiniWorldRefreshReason::FlowTransition});
	TestTrue(TEXT("Player stays put"), Character->GetActorLocation().Equals(QuestLocation));
	TestTrue(TEXT("Dialogue lock survives transition"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());

	TestTrue(TEXT("Set festival night"), Time->JumpToTime(4, 18));
	TestFalse(TEXT("Rest is disabled on festival night"), Flow->RequestRestToNextPeriod());
	int32 PresentedCount = 0;
	int32 ClosedCount = 0;
	int32 ResetCount = 0;
	Flow->OnEndingPresented.AddLambda([&](const FMiniEndingResult&) { ++PresentedCount; });
	Flow->OnEndingClosed.AddLambda([&]() { ++ClosedCount; });
	Flow->OnFlowResetRequested.AddLambda([&]() { ++ResetCount; });
	Phases.Reset();

	TestTrue(TEXT("Enter festival ending"), Flow->RequestTriggerFestivalEnding());
	TestEqual(TEXT("Ending state"), Flow->GetCurrentState(), EMiniFlowState::EndingScreen);
	TestEqual(TEXT("Ending presented once"), PresentedCount, 1);
	TestTrue(TEXT("Ending holds black"), Phases == TArray<EMiniTransitionPhase>{EMiniTransitionPhase::BlackHold});
	Flow->RemoveInputLock(EMiniInputLockReason::Dialogue);
	TestTrue(TEXT("Ending lock owns the controller"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());
	FMiniEndingResult Result;
	TestTrue(TEXT("Ending result cached"), Flow->GetLastEndingResult(Result));
	TestEqual(TEXT("Ending uses completed key quests"), Result.CompletedKeyQuestCount, 1);

	Character->GetCharacterMovement()->Velocity = FVector(100.0, 0.0, 0.0);
	TestTrue(TEXT("Reset from ending"), Flow->RequestResetGame());
	TestEqual(TEXT("Reset broadcasts once"), ResetCount, 1);
	TestEqual(TEXT("Ending closed once"), ClosedCount, 1);
	TestFalse(TEXT("Ending cache cleared"), Flow->GetLastEndingResult(Result));
	TestEqual(TEXT("Free play restored"), Flow->GetCurrentState(), EMiniFlowState::FreePlay);
	TestEqual(TEXT("Day reset"), Time->GetCurrentDay(), 1);
	TestEqual(TEXT("Hour reset"), Time->GetCurrentHour(), 6);
	TestEqual(TEXT("Quest reset"), Quests->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::NotAccepted);
	TestTrue(TEXT("Player returns to start"), Character->GetActorLocation().Equals(StartLocation));
	TestTrue(TEXT("View restored"), Controller->GetControlRotation().Equals(StartRotation));
	TestTrue(TEXT("Movement stopped"), Character->GetCharacterMovement()->Velocity.IsZero());
	TestFalse(TEXT("Controller unlocked"), Controller->IsMoveInputIgnored() || Controller->IsLookInputIgnored());
	TestTrue(TEXT("One additional reset refresh"),
		Refreshes == TArray<EMiniWorldRefreshReason>{EMiniWorldRefreshReason::FlowTransition, EMiniWorldRefreshReason::Reset});

	TestTrue(TEXT("Debug refresh"), Flow->DebugRefreshWorld());
	TestTrue(TEXT("Debug ending bypasses date check"), Flow->DebugTriggerEnding());
	TestTrue(TEXT("Instant reset from ending"), Flow->RequestResetGame(false));
	TestTrue(TEXT("Instant reset from free play"), Flow->RequestResetGame(false));
	return true;
}

#endif
