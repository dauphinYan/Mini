#include "Character/MiniNpcCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Component/NPC/MiniNpcNameplateComponent.h"
#include "Data/MiniGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Component/Interaction/MiniInteractableComponent.h"
#include "Component/NPC/MiniNpcScheduleComponent.h"

AMiniNpcCharacter::AMiniNpcCharacter()
{
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->PrimaryComponentTick.bStartWithTickEnabled = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->GravityScale = 0.0f;
	Movement->DefaultLandMovementMode = MOVE_None;
	Movement->SetMovementMode(MOVE_None);
	Movement->bAutoUpdateTickRegistration = false;
	Movement->PrimaryComponentTick.bStartWithTickEnabled = false;

	ScheduleComponent = CreateDefaultSubobject<UMiniNpcScheduleComponent>(TEXT("ScheduleComponent"));

	InteractableComponent = CreateDefaultSubobject<UMiniInteractableComponent>(TEXT("InteractableComponent"));
	InteractableComponent->InteractableTypeTag = MiniGameplayTags::Interactable_NPC;

	NameplateWidgetComponent = CreateDefaultSubobject<UMiniNpcNameplateComponent>(TEXT("NameplateWidgetComponent"));
	NameplateWidgetComponent->SetupAttachment(RootComponent);
	NameplateWidgetComponent->SetRelativeLocation(FVector(0.0, 0.0, 110.0));

}

void AMiniNpcCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SyncNpcTags();
}

void AMiniNpcCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SyncNpcTags();
}

void AMiniNpcCharacter::SyncNpcTags()
{
	ScheduleComponent->NpcTag = NpcTag;
	InteractableComponent->TargetTag = NpcTag;
}
