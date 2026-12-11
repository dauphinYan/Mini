#include "Component/NPC/MiniNpcScheduleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

void UMiniNpcScheduleComponent::BeginPlay()
{
	Super::BeginPlay();

	bInitialCollisionEnabled = GetOwner()->GetActorEnableCollision();
	bInitialTickEnabled = GetOwner()->IsActorTickEnabled();

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
	{
		bInitialMovementTickEnabled = Movement->IsComponentTickEnabled();
		InitialMovementMode = Movement->MovementMode;
		InitialCustomMovementMode = Movement->CustomMovementMode;
	}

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

	const ACharacter* Character = Cast<ACharacter>(&Owner);
	if (UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
	{
		if (State.bIsPresent)
		{
			Movement->SetMovementMode(InitialMovementMode, InitialCustomMovementMode);
			Movement->SetComponentTickEnabled(bInitialMovementTickEnabled);
		}
		else
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
			Movement->SetComponentTickEnabled(false);
		}
	}

	Owner.SetActorHiddenInGame(!State.bIsPresent);
	OnResolvedStateApplied.Broadcast(State);
}
