#if WITH_DEV_AUTOMATION_TESTS

#include "Data/MiniGameplayTags.h"
#include "Data/World/MiniWorldDirectorConfig.h"
#include "Data/World/MiniWorldDirectorSettings.h"
#include "Debug/MiniDebugSessionController.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/AssertionMacros.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniGlobalDebugEditorTest, "Mini.Editor.GlobalDebugController",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniGlobalDebugEditorTest::RunTest(const FString& Parameters)
{
	using namespace MiniGameplayTags;

	// 使用真实日程、任务和结局配置，世界配置保留一处缺口用于检查失败恢复。
	UMiniWorldDirectorConfig* WorldConfig = NewObject<UMiniWorldDirectorConfig>();
	WorldConfig->EnvironmentPresets.AddDefaulted_GetRef().PresetTag = Env_Preset_MorningSunny;
	WorldConfig->NpcSchedules.AddDefaulted_GetRef().NpcTag = NPC_LaoTie;
	WorldConfig->WorldObjects.AddDefaulted_GetRef().ObjectTag = WorldObject_PlazaStreetLamp;
	for (int32 Day = 1; Day <= 4; ++Day)
	{
		WorldConfig->EnvironmentSlots.Add({Day, Time_Period_Morning, Env_Preset_MorningSunny});
		WorldConfig->EnvironmentSlots.Add({Day, Time_Period_Afternoon, Env_Preset_MorningSunny});
		if (Day != 3)
		{
			WorldConfig->EnvironmentSlots.Add({Day, Time_Period_Night, Env_Preset_MorningSunny});
		}
	}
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
	if (!TestTrue(TEXT("Set game mode"), World->SetGameMode(GameURL)))
	{
		return false;
	}
	World->InitializeActorsForPlay(GameURL);
	const FVector StartLocation(100.0, 200.0, 300.0);
	const FVector AwayLocation(500.0, 500.0, 500.0);
	APlayerStart* Start = World->SpawnActor<APlayerStart>(StartLocation, FRotator::ZeroRotator);
	APlayerController* Player = World->SpawnActor<APlayerController>();
	ACharacter* Pawn = World->SpawnActor<ACharacter>(AwayLocation, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Player start"), Start) || !TestNotNull(TEXT("Player controller"), Player)
		|| !TestNotNull(TEXT("Player pawn"), Pawn))
	{
		return false;
	}
	Player->Possess(Pawn);
	Player->StartSpot = Start;

	FMiniDebugSessionController Debug;
	TestFalse(TEXT("Disconnected session cannot refresh"), Debug.CanApplyAndRefresh());
	if (!TestTrue(TEXT("Bind test game world"), Debug.BindWorld(World))
		|| !TestTrue(TEXT("Configured session can refresh"), Debug.CanApplyAndRefresh()))
	{
		return false;
	}

	UMiniTimeSubsystem* Time = GameInstance->GetSubsystem<UMiniTimeSubsystem>();
	UMiniQuestSubsystem* Quest = GameInstance->GetSubsystem<UMiniQuestSubsystem>();
	UMiniWorldDirectorSubsystem* Director = World->GetSubsystem<UMiniWorldDirectorSubsystem>();
	const FMiniDebugDraftState& Draft = Debug.GetDraftState();
	const FMiniDebugRuntimeState& Runtime = Debug.GetRuntimeState();
	TestTrue(TEXT("Runtime connected"), Runtime.bIsConnected);
	TestEqual(TEXT("All six quest entries are loaded"), Draft.Quests.Num(), 6);
	TestEqual(TEXT("Draft starts at the runtime hour"), Draft.Hour, Time->GetCurrentHour());
	TestFalse(TEXT("Initial draft is clean"), Draft.bHasPendingChanges);

	Debug.SetDraftPeriod(Time_Period_Afternoon);
	TestEqual(TEXT("Afternoon starts at noon"), Draft.Hour, 12);
	Debug.SetDraftDay(2);
	TestEqual(TEXT("Day 2 afternoon previews rain"), Draft.PreviewWeatherTag, Time_Weather_Rainy.GetTag());
	Debug.SetDraftHour(20);
	TestEqual(TEXT("Hour resolves to night"), Draft.PeriodTag, Time_Period_Night.GetTag());
	Debug.SetDraftDay(4);
	Debug.SetDraftPeriod(Time_Period_Night);
	TestEqual(TEXT("Night starts at eighteen"), Draft.Hour, 18);
	TestEqual(TEXT("Final night previews festival weather"), Draft.PreviewWeatherTag, Time_Weather_FestivalNight.GetTag());
	TestEqual(TEXT("Draft never changes the runtime day"), Time->GetCurrentDay(), 1);
	TestEqual(TEXT("Draft never changes the runtime hour"), Time->GetCurrentHour(), 6);

	TestTrue(TEXT("External quest event updates runtime mirror"),
		Quest->SetQuestStateDebug(Quest_BuyFlowers, EMiniQuestState::Accepted));
	TestEqual(TEXT("Dirty time survives external event"), Draft.Day, 4);
	Debug.SyncDraftFromRuntime();
	TestFalse(TEXT("Synchronize discards pending changes"), Draft.bHasPendingChanges);
	TestEqual(TEXT("Synchronize restores live time"), Draft.Hour, 6);

	TArray<EMiniWorldRefreshReason> Refreshes;
	const FDelegateHandle RefreshHandle = Director->OnWorldPresentationRefreshed.AddLambda(
		[&Refreshes](const FMiniWorldRefreshEvent& Event) { Refreshes.Add(Event.Reason); });
	ON_SCOPE_EXIT { Director->OnWorldPresentationRefreshed.Remove(RefreshHandle); };

	Debug.SetDraftDay(3);
	Debug.SetDraftPeriod(Time_Period_Night);
	Debug.SetDraftQuestState(Quest_RepairStreetLamp, EMiniQuestState::Completed);
	AddExpectedError(TEXT("Missing environment slot or preset"), EAutomationExpectedErrorFlags::Contains, 1);
	{
		const auto PreviousHandler = GetEnsureHandler();
		SetEnsureHandler([&PreviousHandler](const FEnsureHandlerArgs& Args)
		{
			return FCString::Strstr(Args.Message, TEXT("Configure the environment slot and preset")) != nullptr
				|| (PreviousHandler && PreviousHandler(Args));
		});
		ON_SCOPE_EXIT { SetEnsureHandler(PreviousHandler); };
		TestFalse(TEXT("Missing presentation slot fails apply"), Debug.ApplyDraftAndRefreshWorld().bSuccess);
	}
	TestEqual(TEXT("Failed apply restores day"), Time->GetCurrentDay(), 1);
	TestEqual(TEXT("Failed apply restores quest"), Quest->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::NotAccepted);
	TestEqual(TEXT("Failed apply publishes no refresh"), Refreshes.Num(), 0);
	TestTrue(TEXT("Failed apply preserves dirty draft"), Draft.bHasPendingChanges);

	Debug.SetDraftDay(4);
	TestTrue(TEXT("Apply date and quest together"), Debug.ApplyDraftAndRefreshWorld().bSuccess);
	TestEqual(TEXT("Applied day"), Time->GetCurrentDay(), 4);
	TestEqual(TEXT("Applied quest"), Quest->GetQuestState(Quest_RepairStreetLamp), EMiniQuestState::Completed);
	TestTrue(TEXT("Exactly one debug refresh"), Refreshes == TArray<EMiniWorldRefreshReason>{EMiniWorldRefreshReason::DebugRefresh});
	TestTrue(TEXT("Runtime mirror includes granted causal tag"), Runtime.ActiveCausalTags.HasTagExact(Causal_StreetLampRepaired));
	TestFalse(TEXT("Apply clears dirty flag"), Draft.bHasPendingChanges);

	const TPair<int32, FGameplayTag> Endings[] = {
		{0, Ending_DimGlow}, {2, Ending_WarmTownNight}, {3, Ending_RadiantFestival}
	};
	for (const auto& Entry : Endings)
	{
		Debug.SetKeyDraftQuestsCompleted(Entry.Key);
		TestTrue(TEXT("Apply key quest preset"), Debug.ApplyDraftAndRefreshWorld().bSuccess);
		TestEqual(TEXT("Preset sets key quest count"), Runtime.CompletedKeyQuestCount, Entry.Key);

		const int32 UnappliedCount = (Entry.Key + 1) % 4;
		Debug.SetKeyDraftQuestsCompleted(UnappliedCount);
		TestTrue(TEXT("Trigger debug ending"), Debug.TriggerEndingDebug().bSuccess);
		TestTrue(TEXT("Runtime mirrors ending result"), Runtime.bHasEndingResult);
		TestEqual(TEXT("Ending uses applied quest count"), Runtime.LastEndingResult.EndingTag, Entry.Value);
		TestEqual(TEXT("Flow enters ending screen"), Runtime.FlowState, EMiniFlowState::EndingScreen);
		TestFalse(TEXT("Ending blocks apply"), Debug.CanApplyAndRefresh());
		TestFalse(TEXT("Ending blocks retrigger"), Debug.CanTriggerEnding());
		TestTrue(TEXT("Ending allows reset"), Debug.CanResetGame());
		TestTrue(TEXT("Move away before restart"), Pawn->SetActorLocation(AwayLocation));
		TestTrue(TEXT("Reset from ending"), Debug.ResetGameDebug().bSuccess);
		TestEqual(TEXT("Reset returns to free play"), Runtime.FlowState, EMiniFlowState::FreePlay);
		TestEqual(TEXT("Reset restores first day"), Time->GetCurrentDay(), 1);
		TestEqual(TEXT("Reset restores six o'clock"), Time->GetCurrentHour(), 6);
		TestTrue(TEXT("Reset restores spawn position"), Pawn->GetActorLocation().Equals(StartLocation));
		TestFalse(TEXT("Reset clears ending"), Runtime.bHasEndingResult);
		TestFalse(TEXT("Reset clears draft difference"), Draft.bHasPendingChanges);
		for (const FMiniDebugQuestItem& QuestItem : Draft.Quests)
		{
			TestEqual(TEXT("Reset restores every quest"), QuestItem.RuntimeState, EMiniQuestState::NotAccepted);
		}
	}

	TestTrue(TEXT("Start a normal fade"), World->GetSubsystem<UMiniGameFlowSubsystem>()->RequestAdvanceHours(1));
	TestEqual(TEXT("Flow transition updates the mirror"), Runtime.FlowState, EMiniFlowState::FadingOut);
	TestFalse(TEXT("Transition blocks apply"), Debug.CanApplyAndRefresh());
	TestFalse(TEXT("Transition blocks ending"), Debug.CanTriggerEnding());
	TestFalse(TEXT("Transition blocks reset"), Debug.CanResetGame());
	Debug.UnbindWorld();
	TestFalse(TEXT("Unbound session has no runtime mirror"), Runtime.bIsConnected);
	TestTrue(TEXT("Former world can still change"), Time->JumpToTime(2, 12));
	TestFalse(TEXT("Detached session ignores previous world"), Runtime.bIsConnected);
	TestTrue(TEXT("Detached session has no old quest rows"), Draft.Quests.IsEmpty());
	return true;
}

#endif
