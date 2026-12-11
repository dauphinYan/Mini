#include "Component/Interaction/MiniInteractableComponent.h"
#include "Data/Interaction/MiniDialogueConfig.h"
#include "Data/MiniGameplayTags.h"
#include "Engine/World.h"
#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Component/NPC/MiniNpcScheduleComponent.h"

UMiniInteractableComponent::UMiniInteractableComponent()
{
	InteractableTypeTag = MiniGameplayTags::Interactable_NPC;
}

void UMiniInteractableComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>())
	{
		Interaction->RegisterInteractable(this);
	}
}

void UMiniInteractableComponent::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>())
	{
		Interaction->UnregisterInteractable(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool UMiniInteractableComponent::IsTargetAvailable() const
{
	if (!TargetTag.IsValid() || !IsValid(GetOwner()) || GetOwner()->IsHidden() || TargetActorOverride.IsStale())
	{
		return false;
	}

	if (const AActor* Target = TargetActorOverride.Get(); Target && Target->IsHidden())
	{
		return false;
	}

	const UMiniNpcScheduleComponent* Schedule = GetOwner()->FindComponentByClass<UMiniNpcScheduleComponent>();
	return !Schedule || Schedule->GetCurrentResolvedState().bIsPresent;
}

bool UMiniInteractableComponent::IsInRange(const FVector& PlayerLocation) const
{
	const FVector Location = GetOwner()->GetActorLocation();
	return FVector::DistSquared2D(Location, PlayerLocation) <= FMath::Square(InteractionRadius)
		&& FMath::Abs(Location.Z - PlayerLocation.Z) <= MaxVerticalDistance;
}

FText UMiniInteractableComponent::GetDisplayName() const
{
	const UWorld* World = GetWorld();
	const UMiniInteractionSubsystem* Interaction = World ? World->GetSubsystem<UMiniInteractionSubsystem>() : nullptr;
	return GetDisplayName(Interaction ? Interaction->GetDialogueConfig() : nullptr);
}

FText UMiniInteractableComponent::GetDisplayName(const UMiniDialogueConfig* Config) const
{
	if (!DisplayNameOverride.IsEmpty())
	{
		return DisplayNameOverride;
	}

	const FMiniInteractableMetaConfig* Meta = Config ? Config->FindInteractableMeta(TargetTag) : nullptr;
	if (Meta && !Meta->DisplayName.IsEmpty())
	{
		return Meta->DisplayName;
	}

	return TargetTag.IsValid() ? FText::FromName(TargetTag.GetTagName()) : FText::GetEmpty();
}
