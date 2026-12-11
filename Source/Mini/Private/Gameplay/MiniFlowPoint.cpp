#include "Gameplay/MiniFlowPoint.h"
#include "Components/SceneComponent.h"
#include "Data/MiniGameplayTags.h"
#include "Component/Interaction/MiniInteractableComponent.h"

AMiniFlowPoint::AMiniFlowPoint()
{
	PointRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PointRoot"));
	SetRootComponent(PointRoot);
	InteractableComponent = CreateDefaultSubobject<UMiniInteractableComponent>(TEXT("Interactable"));
	InteractableComponent->InteractableType = EMiniInteractableType::Bed;
}

void AMiniFlowPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SyncInteractableComponent();
}

void AMiniFlowPoint::BeginPlay()
{
	SyncInteractableComponent();
	Super::BeginPlay();
}

void AMiniFlowPoint::SyncInteractableComponent()
{
	using namespace MiniGameplayTags;
	switch (Action)
	{
	case EMiniFlowAction::Rest:
		InteractableComponent->InteractableType = EMiniInteractableType::Bed;
		InteractableComponent->TargetTag = Interactable_Bed;
		break;
	case EMiniFlowAction::Festival:
		InteractableComponent->InteractableType = EMiniInteractableType::FestivalPoint;
		InteractableComponent->TargetTag = Interactable_FestivalPoint;
		break;
	case EMiniFlowAction::QuestObject:
		InteractableComponent->InteractableType = EMiniInteractableType::QuestObject;
		InteractableComponent->TargetTag = ObjectTag;
		break;
	case EMiniFlowAction::NoticeBoard:
		InteractableComponent->InteractableType = EMiniInteractableType::NoticeBoard;
		InteractableComponent->TargetTag = Interactable_NoticeBoard;
		break;
	}
	InteractableComponent->TargetActorOverride = TargetActor;
	InteractableComponent->InteractionRadius = InteractionRadius;
}
