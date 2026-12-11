#if WITH_DEV_AUTOMATION_TESTS

#include "Data/MiniGameplayTags.h"
#include "Data/World/MiniWorldDirectorConfig.h"
#include "Misc/AutomationTest.h"
#include "Subsystem/World/MiniWorldStateEvaluator.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniWorldEvaluatorPriorityTest, "Mini.WorldDirector.Evaluator.Priority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniWorldEvaluatorPriorityTest::RunTest(const FString& Parameters)
{
	using namespace MiniGameplayTags;

	FMiniNpcScheduleDefinition Schedule;
	Schedule.NpcTag = NPC_LaoTie;

	FMiniNpcScheduleRule& Routine = Schedule.Rules.AddDefaulted_GetRef();
	Routine.AnchorLocationTag = Location_Tavern_LaoTie;

	FMiniNpcScheduleRule& Rain = Schedule.Rules.AddDefaulted_GetRef();
	Rain.Priority = EMiniWorldRulePriority::WeatherOverride;
	Rain.Condition.RequiredWeatherTags.AddTag(Time_Weather_Rainy);
	Rain.Condition.RequiredWeatherTags.AddTag(Time_Weather_Cloudy);
	Rain.AnchorLocationTag = Location_Blacksmith_Shelter;

	FMiniNpcScheduleRule& Specific = Schedule.Rules.AddDefaulted_GetRef();
	Specific.Priority = EMiniWorldRulePriority::CausalOverride;
	Specific.Condition.MinDay = 3;
	Specific.Condition.MaxDay = 3;
	Specific.Condition.RequiredPeriodTags.AddTag(Time_Period_Night);
	Specific.Condition.RequiredCausalTags.AddTag(Causal_StreetLampRepaired);
	Specific.Condition.RequiredCausalTags.AddTag(Causal_LanternsRescued);
	Specific.Condition.BlockedCausalTags.AddTag(Causal_RehearsalCompleted);
	Specific.AnchorLocationTag = Location_Plaza_LaoTie;

	FMiniNpcScheduleRule General = Specific;
	General.Condition.MinDay = 0;
	General.Condition.MaxDay = 0;
	General.AnchorLocationTag = Location_Plaza;
	Schedule.Rules.Add(General);

	FMiniWorldEvalContext Context;
	Context.Day = 3;
	Context.PeriodTag = Time_Period_Night;
	Context.WeatherTag = Time_Weather_Sunny;
	auto ResolveLocation = [&Schedule, &Context]()
	{
		return FMiniWorldStateEvaluator::EvaluateNpc(Schedule, Context).AnchorLocationTag;
	};

	TestTrue(TEXT("Routine applies without overrides"), ResolveLocation() == Location_Tavern_LaoTie);
	Context.WeatherTag = Time_Weather_Rainy;
	TestTrue(TEXT("Weather overrides routine"), ResolveLocation() == Location_Blacksmith_Shelter);
	Context.ActiveCausalTags.AddTag(Causal_StreetLampRepaired);
	TestTrue(TEXT("Causal rule requires all tags"), ResolveLocation() == Location_Blacksmith_Shelter);
	Context.ActiveCausalTags.AddTag(Causal_LanternsRescued);
	TestTrue(TEXT("Specific day beats a later general rule"), ResolveLocation() == Location_Plaza_LaoTie);

	FMiniNpcScheduleRule Later = Schedule.Rules[2];
	Later.AnchorLocationTag = Location_Plaza_AMo;
	Schedule.Rules.Add(Later);
	TestTrue(TEXT("Later rule wins when equally specific"), ResolveLocation() == Location_Plaza_AMo);

	Context.ActiveCausalTags.AddTag(Causal_RehearsalCompleted);
	TestTrue(TEXT("Blocked causal tag restores the weather override"), ResolveLocation() == Location_Blacksmith_Shelter);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniWorldEvaluatorSnapshotTest, "Mini.WorldDirector.Evaluator.Snapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniWorldEvaluatorSnapshotTest::RunTest(const FString& Parameters)
{
	using namespace MiniGameplayTags;

	UMiniWorldDirectorConfig* Config = NewObject<UMiniWorldDirectorConfig>();
	Config->EnvironmentPresets.AddDefaulted_GetRef().PresetTag = Env_Preset_AfternoonRainy;
	FMiniEnvironmentSlotRule& Slot = Config->EnvironmentSlots.AddDefaulted_GetRef();
	Slot.Day = 2;
	Slot.PeriodTag = Time_Period_Afternoon;
	Slot.PresetTag = Env_Preset_AfternoonRainy;
	Slot.bEnableRainFx = true;

	FMiniNpcScheduleDefinition& Schedule = Config->NpcSchedules.AddDefaulted_GetRef();
	Schedule.NpcTag = NPC_LaoTie;
	FMiniNpcScheduleRule& Work = Schedule.Rules.AddDefaulted_GetRef();
	Work.AnchorLocationTag = Location_Blacksmith_Forge;

	FMiniWorldObjectDefinition& Furnace = Config->WorldObjects.AddDefaulted_GetRef();
	Furnace.ObjectTag = WorldObject_BlacksmithFurnace;
	FMiniWorldObjectStateRule& FurnaceOn = Furnace.Rules.AddDefaulted_GetRef();
	FurnaceOn.Condition.MinDay = 2;
	FurnaceOn.Condition.MaxDay = 2;
	FurnaceOn.Condition.RequiredPeriodTags.AddTag(Time_Period_Afternoon);
	FurnaceOn.bLit = true;
	FurnaceOn.bFxActive = true;

	TestTrue(TEXT("Config accepts independent NPC and object rules"), Config->HasValidDefinitions());

	FMiniWorldEvalContext Context;
	Context.Day = 2;
	Context.PeriodTag = Time_Period_Afternoon;
	Context.WeatherTag = Time_Weather_Rainy;
	FMiniWorldPresentationSnapshot Snapshot;
	const bool bFirstEvaluation = FMiniWorldStateEvaluator::EvaluateWorld(*Config, Context, Snapshot);
	if (!TestTrue(TEXT("Initial evaluation succeeds"), bFirstEvaluation))
	{
		return false;
	}

	TestTrue(TEXT("Environment uses the selected day's rainy preset"),
		Snapshot.EnvironmentState.bEnableRainFx && Snapshot.EnvironmentState.PresetTag == Env_Preset_AfternoonRainy);
	const FMiniWorldObjectResolvedState& LitFurnace = Snapshot.ObjectStates.FindChecked(WorldObject_BlacksmithFurnace);
	TestTrue(TEXT("World context lights the furnace"), LitFurnace.bLit && LitFurnace.bFxActive);

	FMiniNpcScheduleRule& Away = Schedule.Rules.AddDefaulted_GetRef();
	Away.Priority = EMiniWorldRulePriority::WeatherOverride;
	Away.bIsPresent = false;
	Away.Condition.RequiredWeatherTags.AddTag(Time_Weather_Rainy);

	const bool bSecondEvaluation = FMiniWorldStateEvaluator::EvaluateWorld(*Config, Context, Snapshot);
	if (!TestTrue(TEXT("Reevaluation succeeds"), bSecondEvaluation))
	{
		return false;
	}

	TestFalse(TEXT("Weather override marks the NPC absent"), Snapshot.NpcStates.FindChecked(NPC_LaoTie).bIsPresent);
	const FMiniWorldObjectResolvedState& UnchangedFurnace = Snapshot.ObjectStates.FindChecked(WorldObject_BlacksmithFurnace);
	TestTrue(TEXT("Changing the NPC's presence leaves the furnace lit"), UnchangedFurnace.bLit && UnchangedFurnace.bFxActive);

	Away.bIsPresent = true;
	Away.AnchorLocationTag = Location_Blacksmith_Shelter;
	FurnaceOn.Condition.RequiredWeatherTags.AddTag(Time_Weather_Sunny);
	if (!TestTrue(TEXT("Evaluation with a different object rule succeeds"), FMiniWorldStateEvaluator::EvaluateWorld(*Config, Context, Snapshot)))
	{
		return false;
	}

	const FMiniNpcResolvedState& ShelteringNpc = Snapshot.NpcStates.FindChecked(NPC_LaoTie);
	TestTrue(TEXT("Changing the furnace rule leaves the NPC in the shelter"),
		ShelteringNpc.bIsPresent && ShelteringNpc.AnchorLocationTag == Location_Blacksmith_Shelter);
	const FMiniWorldObjectResolvedState& UnlitFurnace = Snapshot.ObjectStates.FindChecked(WorldObject_BlacksmithFurnace);
	TestTrue(TEXT("Furnace returns to its defaults"), UnlitFurnace.bVisible && !UnlitFurnace.bLit && !UnlitFurnace.bFxActive);

	const FMiniEnvironmentSlotRule DuplicateSlot = Slot;
	Config->EnvironmentSlots.Add(DuplicateSlot);
	TestFalse(TEXT("Config rejects duplicate day and period slots"), Config->HasValidDefinitions());
	Config->EnvironmentSlots.Pop();
	Config->EnvironmentSlots[0].PresetTag = Env_Preset_FestivalNight;
	TestFalse(TEXT("Config rejects a missing preset reference"), Config->HasValidDefinitions());
	Config->EnvironmentSlots[0].PresetTag = Env_Preset_AfternoonRainy;
	Schedule.Rules[0].AnchorLocationTag = FGameplayTag();
	TestFalse(TEXT("Config rejects a missing anchor tag for a present NPC"), Config->HasValidDefinitions());
	return true;
}

#endif
