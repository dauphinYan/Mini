#include "Subsystem/World/MiniWorldDirectorSubsystem.h"
#include "Data/MiniGameplayTags.h"
#include "Data/World/MiniWorldDirectorConfig.h"
#include "Data/World/MiniWorldDirectorSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldStateEvaluator.h"
#include "World/MiniEnvironmentController.h"
#include "World/MiniNpcAnchorPoint.h"
#include "Component/NPC/MiniNpcScheduleComponent.h"
#include "Component/World/MiniWorldObjectComponent.h"

DEFINE_LOG_CATEGORY(LogMiniWorld);

bool UMiniWorldDirectorSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE)
		&& Super::ShouldCreateSubsystem(Outer);
}

void UMiniWorldDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const TSoftObjectPtr<UMiniWorldDirectorConfig>& Asset = GetDefault<UMiniWorldDirectorSettings>()->WorldDirectorConfig;
	DirectorConfig = Asset.LoadSynchronous();
	if (!DirectorConfig || !DirectorConfig->HasValidDefinitions())
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Failed to load a valid world director config: %s."), *Asset.ToString());
		ensureAlwaysMsgf(false, TEXT("Bind and validate the config in Mini World Director Settings."));
		DirectorConfig = nullptr;
	}
}

void UMiniWorldDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	InitialSyncHandle = InWorld.OnWorldBeginPlay.AddUObject(this, &UMiniWorldDirectorSubsystem::HandleInitialSync);
}

void UMiniWorldDirectorSubsystem::HandleInitialSync()
{
	if (HasValidConfig())
	{
		RefreshWorldPresentation(EMiniWorldRefreshReason::InitialSync);
	}
}

void UMiniWorldDirectorSubsystem::Deinitialize()
{
	GetWorld()->OnWorldBeginPlay.Remove(InitialSyncHandle);
	InitialSyncHandle.Reset();
	OnWorldPresentationRefreshed.Clear();

	RegisteredAnchors.Reset();
	RegisteredNpcs.Reset();
	RegisteredObjects.Reset();
	EnvironmentController.Reset();
	CurrentSnapshot = {};
	DirectorConfig = nullptr;

	Super::Deinitialize();
}

bool UMiniWorldDirectorSubsystem::RefreshWorldPresentation(EMiniWorldRefreshReason Reason)
{
	if (PendingSnapshot)
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Cannot refresh world presentation while applying another snapshot."));
		return false;
	}

	if (!HasValidConfig())
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Cannot refresh world presentation without a valid world director config."));
		ensureMsgf(false, TEXT("Bind and validate the config in Mini World Director Settings."));
		return false;
	}

	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UMiniTimeSubsystem* Time = GameInstance ? GameInstance->GetSubsystem<UMiniTimeSubsystem>() : nullptr;
	const UMiniQuestSubsystem* Quest = GameInstance ? GameInstance->GetSubsystem<UMiniQuestSubsystem>() : nullptr;
	if (!Time || !Time->HasValidConfig() || !Quest || !Quest->HasValidConfig())
	{
		UE_LOG(LogMiniWorld, Error, TEXT("World presentation requires initialized time and quest subsystems with valid configs."));
		ensureMsgf(false, TEXT("Initialize and configure the time and quest subsystems before refreshing."));
		return false;
	}

	const FMiniTimeSnapshot TimeSnapshot = Time->GetCurrentTimeSnapshot();
	const FMiniWorldEvalContext Context = {TimeSnapshot.Day, TimeSnapshot.PeriodTag, TimeSnapshot.WeatherTag, Quest->GetActiveCausalTags()};
	FMiniWorldPresentationSnapshot Snapshot;
	if (!FMiniWorldStateEvaluator::EvaluateWorld(*DirectorConfig, Context, Snapshot))
	{
		return false;
	}

	TMap<FGameplayTag, FTransform> NpcTransforms;
	for (const auto& Entry : Snapshot.NpcStates)
	{
		const FMiniNpcResolvedState& State = Entry.Value;
		if (State.bIsPresent)
		{
			const AMiniNpcAnchorPoint* Anchor = FindRequiredAnchor(State);
			if (!Anchor)
			{
				return false;
			}
			NpcTransforms.Add(Entry.Key, Anchor->GetActorTransform());
		}
	}

	{
		TGuardValue<const FMiniWorldPresentationSnapshot*> ApplyingSnapshot(PendingSnapshot, &Snapshot);
		const auto Npcs = RegisteredNpcs;
		const auto Objects = RegisteredObjects;

		const FMiniEnvironmentResolvedState& Environment = Snapshot.EnvironmentState;
		if (AMiniEnvironmentController* Controller = EnvironmentController.Get())
		{
			Controller->ApplyEnvironmentState(Environment, *DirectorConfig->FindEnvironmentPreset(Environment.PresetTag));
		}

		for (const auto& Entry : Npcs)
		{
			UMiniNpcScheduleComponent* Component = Entry.Value.Get();
			if (Component && Component->HasBegunPlay())
			{
				Component->ApplyResolvedState(Snapshot.NpcStates.FindChecked(Entry.Key), NpcTransforms.Find(Entry.Key));
			}
		}

		for (const auto& Entry : Objects)
		{
			UMiniWorldObjectComponent* Component = Entry.Value.Get();
			if (Component && Component->HasBegunPlay())
			{
				Component->ApplyResolvedState(Snapshot.ObjectStates.FindChecked(Entry.Key));
			}
		}
	}

	CurrentSnapshot = MoveTemp(Snapshot);
	OnWorldPresentationRefreshed.Broadcast({Reason, CurrentSnapshot});
	return true;
}

void UMiniWorldDirectorSubsystem::RegisterAnchorPoint(AMiniNpcAnchorPoint* Anchor)
{
	const FGameplayTag Tag = Anchor->LocationTag;
	const FGameplayTag LocationRoot = MiniGameplayTags::Location_Plaza.GetTag().RequestDirectParent();
	if (Tag == LocationRoot || !Tag.MatchesTag(LocationRoot))
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Invalid anchor tag %s on %s."), *Tag.ToString(), *GetNameSafe(Anchor));
		return;
	}

	TWeakObjectPtr<AMiniNpcAnchorPoint>& Entry = RegisteredAnchors.FindOrAdd(Tag);
	if (Entry.IsValid() && Entry.Get() != Anchor)
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Duplicate anchor %s on %s and %s."),
			*Tag.ToString(), *GetNameSafe(Entry.Get()), *GetNameSafe(Anchor));
		return;
	}

	Entry = Anchor;
	const auto Npcs = RegisteredNpcs;
	for (const auto& Pair : Npcs)
	{
		UMiniNpcScheduleComponent* Npc = Pair.Value.Get();
		const FMiniNpcResolvedState* State = GetSnapshotForRegistration().NpcStates.Find(Pair.Key);
		if (Npc && State && State->bIsPresent && State->AnchorLocationTag == Tag)
		{
			SyncNpc(*Npc, *State);
		}
	}
}

void UMiniWorldDirectorSubsystem::UnregisterAnchorPoint(AMiniNpcAnchorPoint* Anchor)
{
	const TWeakObjectPtr<AMiniNpcAnchorPoint>* Entry = RegisteredAnchors.Find(Anchor->LocationTag);
	if (Entry && *Entry == TWeakObjectPtr<AMiniNpcAnchorPoint>(Anchor))
	{
		RegisteredAnchors.Remove(Anchor->LocationTag);
	}
}

void UMiniWorldDirectorSubsystem::RegisterNpcComponent(UMiniNpcScheduleComponent* NpcComp)
{
	const FGameplayTag Tag = NpcComp->NpcTag;
	if (!DirectorConfig || !DirectorConfig->FindNpcSchedule(Tag))
	{
		if (DirectorConfig)
		{
			UE_LOG(LogMiniWorld, Error, TEXT("No NPC schedule for %s on %s."), *Tag.ToString(), *GetNameSafe(NpcComp->GetOwner()));
		}
		return;
	}

	TWeakObjectPtr<UMiniNpcScheduleComponent>& Entry = RegisteredNpcs.FindOrAdd(Tag);
	if (Entry.IsValid() && Entry.Get() != NpcComp)
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Duplicate NPC registration: %s."), *Tag.ToString());
		return;
	}

	Entry = NpcComp;
	if (const FMiniNpcResolvedState* State = GetSnapshotForRegistration().NpcStates.Find(Tag))
	{
		SyncNpc(*NpcComp, *State);
	}
}

void UMiniWorldDirectorSubsystem::UnregisterNpcComponent(UMiniNpcScheduleComponent* NpcComp)
{
	const TWeakObjectPtr<UMiniNpcScheduleComponent>* Entry = RegisteredNpcs.Find(NpcComp->NpcTag);
	if (Entry && *Entry == TWeakObjectPtr<UMiniNpcScheduleComponent>(NpcComp))
	{
		RegisteredNpcs.Remove(NpcComp->NpcTag);
	}
}

void UMiniWorldDirectorSubsystem::RegisterWorldObjectComponent(UMiniWorldObjectComponent* ObjComp)
{
	const FGameplayTag Tag = ObjComp->ObjectTag;
	if (!DirectorConfig || !DirectorConfig->FindWorldObjectDefinition(Tag))
	{
		if (DirectorConfig)
		{
			UE_LOG(LogMiniWorld, Error, TEXT("No world object definition for %s on %s."),
				*Tag.ToString(), *GetNameSafe(ObjComp->GetOwner()));
		}
		return;
	}

	RegisteredObjects.AddUnique(Tag, TWeakObjectPtr<UMiniWorldObjectComponent>(ObjComp));
	if (const FMiniWorldObjectResolvedState* State = GetSnapshotForRegistration().ObjectStates.Find(Tag))
	{
		ObjComp->ApplyResolvedState(*State);
	}
}

void UMiniWorldDirectorSubsystem::UnregisterWorldObjectComponent(UMiniWorldObjectComponent* ObjComp)
{
	RegisteredObjects.RemoveSingle(ObjComp->ObjectTag, TWeakObjectPtr<UMiniWorldObjectComponent>(ObjComp));
}

void UMiniWorldDirectorSubsystem::RegisterEnvironmentController(AMiniEnvironmentController* Controller)
{
	if (EnvironmentController.IsValid() && EnvironmentController.Get() != Controller)
	{
		UE_LOG(LogMiniWorld, Error, TEXT("Only one environment controller may register in %s."), *GetNameSafe(GetWorld()));
		return;
	}

	EnvironmentController = Controller;
	const FMiniEnvironmentResolvedState& State = GetSnapshotForRegistration().EnvironmentState;
	if (State.PresetTag.IsValid())
	{
		Controller->ApplyEnvironmentState(State, *DirectorConfig->FindEnvironmentPreset(State.PresetTag));
	}
}

void UMiniWorldDirectorSubsystem::UnregisterEnvironmentController(AMiniEnvironmentController* Controller)
{
	if (EnvironmentController == TWeakObjectPtr<AMiniEnvironmentController>(Controller))
	{
		EnvironmentController.Reset();
	}
}

FText UMiniWorldDirectorSubsystem::GetNpcDisplayName(const FGameplayTag& NpcTag) const
{
	const FMiniNpcScheduleDefinition* Definition = DirectorConfig ? DirectorConfig->FindNpcSchedule(NpcTag) : nullptr;
	return Definition ? Definition->DisplayName : FText::GetEmpty();
}

bool UMiniWorldDirectorSubsystem::GetResolvedNpcState(const FGameplayTag& NpcTag, FMiniNpcResolvedState& OutState) const
{
	if (const FMiniNpcResolvedState* State = CurrentSnapshot.NpcStates.Find(NpcTag))
	{
		OutState = *State;
		return true;
	}

	return false;
}

bool UMiniWorldDirectorSubsystem::GetResolvedObjectState(const FGameplayTag& ObjectTag, FMiniWorldObjectResolvedState& OutState) const
{
	if (const FMiniWorldObjectResolvedState* State = CurrentSnapshot.ObjectStates.Find(ObjectTag))
	{
		OutState = *State;
		return true;
	}

	return false;
}

bool UMiniWorldDirectorSubsystem::IsNpcPresentInArea(const FGameplayTag& NpcTag, const FGameplayTag& AreaTag) const
{
	const FMiniNpcResolvedState* State = CurrentSnapshot.NpcStates.Find(NpcTag);
	return State && State->bIsPresent && State->AnchorLocationTag.MatchesTag(AreaTag);
}

bool UMiniWorldDirectorSubsystem::HasValidConfig() const
{
	return DirectorConfig != nullptr;
}

const FMiniWorldPresentationSnapshot& UMiniWorldDirectorSubsystem::GetSnapshotForRegistration() const
{
	return PendingSnapshot ? *PendingSnapshot : CurrentSnapshot;
}

const AMiniNpcAnchorPoint* UMiniWorldDirectorSubsystem::FindRequiredAnchor(const FMiniNpcResolvedState& State) const
{
	const TWeakObjectPtr<AMiniNpcAnchorPoint>* Entry = RegisteredAnchors.Find(State.AnchorLocationTag);
	if (Entry && Entry->IsValid())
	{
		return Entry->Get();
	}

	UE_LOG(LogMiniWorld, Error, TEXT("Missing anchor %s for NPC %s."),
		*State.AnchorLocationTag.ToString(), *State.NpcTag.ToString());
	ensureMsgf(false, TEXT("Place a world anchor with the exact Location Tag from the NPC schedule."));
	return nullptr;
}

void UMiniWorldDirectorSubsystem::SyncNpc(UMiniNpcScheduleComponent& NpcComponent, const FMiniNpcResolvedState& State) const
{
	if (!State.bIsPresent)
	{
		NpcComponent.ApplyResolvedState(State, nullptr);
		return;
	}

	if (const AMiniNpcAnchorPoint* Anchor = FindRequiredAnchor(State))
	{
		const FTransform Transform = Anchor->GetActorTransform();
		NpcComponent.ApplyResolvedState(State, &Transform);
	}
}
