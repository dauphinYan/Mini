#include "World/MiniNpcScheduleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

void UMiniNpcScheduleComponent::BeginPlay()
{
	Super::BeginPlay();

	bInitialCollisionEnabled = GetOwner()->GetActorEnableCollision();
	bInitialTickEnabled = GetOwner()->IsActorTickEnabled();

	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->RegisterNpcComponent(this);
	}
}

void UMiniNpcScheduleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->UnregisterNpcComponent(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UMiniNpcScheduleComponent::ApplyResolvedState(const FMiniNpcResolvedState& State, const FTransform* TargetTransform)
{
	AActor& Owner = *GetOwner();
	if (State.bIsPresent)
	{
		check(TargetTransform);
		Owner.SetActorLocationAndRotation(TargetTransform->GetLocation(), TargetTransform->GetRotation(),
			false, nullptr, ETeleportType::TeleportPhysics);
	}

	CurrentResolvedState = State;
	Owner.SetActorEnableCollision(State.bIsPresent && bInitialCollisionEnabled);
	Owner.SetActorTickEnabled(State.bIsPresent && bInitialTickEnabled);
	Owner.SetActorHiddenInGame(!State.bIsPresent);
}
