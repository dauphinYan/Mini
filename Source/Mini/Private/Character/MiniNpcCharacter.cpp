#include "Character/MiniNpcCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gameplay/MiniInteractableComponent.h"
#include "World/MiniNpcScheduleComponent.h"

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
	InteractableComponent->InteractableType = EMiniInteractableType::Npc;

	NameplateWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("NameplateWidgetComponent"));
	NameplateWidgetComponent->SetupAttachment(RootComponent);
	NameplateWidgetComponent->SetRelativeLocation(FVector(0.0, 0.0, 110.0));
	NameplateWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	NameplateWidgetComponent->SetDrawAtDesiredSize(true);
	NameplateWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NameplateWidgetComponent->SetGenerateOverlapEvents(false);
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

void AMiniNpcCharacter::BeginPlay()
{
	// 组件注册时可立即应用已有快照。
	ScheduleComponent->OnResolvedStateApplied.AddUObject(this, &ThisClass::HandleNpcStateApplied);
	Super::BeginPlay();

	// 铭牌组件启动时会自行开启 Tick。
	HandleNpcStateApplied(ScheduleComponent->GetCurrentResolvedState());
}

void AMiniNpcCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	ScheduleComponent->OnResolvedStateApplied.RemoveAll(this);
	Super::EndPlay(EndPlayReason);
}

void AMiniNpcCharacter::SyncNpcTags()
{
	ScheduleComponent->NpcTag = NpcTag;
	InteractableComponent->TargetTag = NpcTag;
}

void AMiniNpcCharacter::HandleNpcStateApplied(const FMiniNpcResolvedState& State)
{
	NameplateWidgetComponent->SetVisibility(State.bIsPresent);
	if (!State.bIsPresent)
	{
		// 停止 Tick 前先移出屏幕层。
		NameplateWidgetComponent->UpdateWidget();
	}
	NameplateWidgetComponent->SetComponentTickEnabled(State.bIsPresent);
}
