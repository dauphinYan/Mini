#include "Gameplay/MiniFlowPoint.h"
#include "Components/SceneComponent.h"
#include "Data/MiniGameplayTags.h"
#include "Component/Interaction/MiniInteractableComponent.h"

AMiniFlowPoint::AMiniFlowPoint()
{
	PointRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PointRoot"));
	SetRootComponent(PointRoot);
	InteractableComponent = CreateDefaultSubobject<UMiniInteractableComponent>(TEXT("Interactable"));
	InteractableComponent->InteractableTypeTag = MiniGameplayTags::Interactable_Facility_Bed;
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
		InteractableComponent->InteractableTypeTag = Interactable_Facility_Bed;
		InteractableComponent->TargetTag = Interactable_Bed;
		break;
	case EMiniFlowAction::Festival:
		InteractableComponent->InteractableTypeTag = Interactable_Facility_FestivalPoint;
		InteractableComponent->TargetTag = Interactable_FestivalPoint;
		break;
	case EMiniFlowAction::QuestObject:
		InteractableComponent->InteractableTypeTag = Interactable_Object_Quest;
		InteractableComponent->TargetTag = ObjectTag;
		break;
	case EMiniFlowAction::NoticeBoard:
		InteractableComponent->InteractableTypeTag = Interactable_Object_NoticeBoard;
		InteractableComponent->TargetTag = Interactable_NoticeBoard;
		break;
	}
	InteractableComponent->TargetActorOverride = TargetActor;
	InteractableComponent->InteractionRadius = InteractionRadius;
}
