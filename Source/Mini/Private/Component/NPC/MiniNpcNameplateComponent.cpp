#include "Component/NPC/MiniNpcNameplateComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Component/Interaction/MiniInteractableComponent.h"
#include "UI/Nameplate/MiniNpcNameplateWidget.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"
#include "Component/NPC/MiniNpcScheduleComponent.h"

UMiniNpcNameplateComponent::UMiniNpcNameplateComponent()
{
	SetWidgetClass(UMiniNpcNameplateWidget::StaticClass());
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetPivot(FVector2D(0.5, 1.0));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetVisibility(false);
}

void UMiniNpcNameplateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetWorld()->IsGameWorld() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	Schedule = GetOwner()->FindComponentByClass<UMiniNpcScheduleComponent>();
	if (!Schedule.IsValid())
	{
		return;
	}

	GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>()->OnFlowStateChanged.AddUObject(this, &ThisClass::HandleFlowChanged);
	UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>();
	Interaction->OnDialogueOpened.AddUObject(this, &ThisClass::HandleDialogueOpened);
	Interaction->OnDialogueClosed.AddUObject(this, &ThisClass::HandleDialogueClosed);
	Schedule->OnResolvedStateApplied.AddUObject(this, &ThisClass::HandleScheduleApplied);

	GetWorld()->GetTimerManager().SetTimer(VisibilityTimer, this, &ThisClass::RefreshVisibility, 0.15f, true);
	HandleScheduleApplied(Schedule->GetCurrentResolvedState());
}

void UMiniNpcNameplateComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(VisibilityTimer);
	if (Schedule.IsValid())
	{
		Schedule->OnResolvedStateApplied.RemoveAll(this);
	}
	if (UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>())
	{
		Flow->OnFlowStateChanged.RemoveAll(this);
	}
	if (UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>())
	{
		Interaction->OnDialogueOpened.RemoveAll(this);
		Interaction->OnDialogueClosed.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UMiniNpcNameplateComponent::HandleScheduleApplied(const FMiniNpcResolvedState& State)
{
	if (UMiniNpcNameplateWidget* Nameplate = Cast<UMiniNpcNameplateWidget>(GetUserWidgetObject()))
	{
		Nameplate->TakeWidget(); // 原生铭牌的控件树在首次构建时创建。
		Nameplate->UpdateNameplate(ResolveDisplayName(), State.StatusLabel, AccentColor);
	}
	RefreshVisibility();
}

void UMiniNpcNameplateComponent::HandleFlowChanged(EMiniFlowState, EMiniFlowState)
{
	RefreshVisibility();
}

void UMiniNpcNameplateComponent::HandleDialogueOpened(const FMiniActiveDialogueView&)
{
	RefreshVisibility();
}

void UMiniNpcNameplateComponent::HandleDialogueClosed(EMiniDialogueCloseReason)
{
	RefreshVisibility();
}

void UMiniNpcNameplateComponent::RefreshVisibility()
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	const UMiniInteractionSubsystem* Interaction = GetWorld()->GetSubsystem<UMiniInteractionSubsystem>();
	const bool bShow = Schedule.IsValid() && Schedule->GetCurrentResolvedState().bIsPresent
		&& !Flow->IsBusy() && !(bHideDuringDialogue && Interaction->IsDialogueActive())
		&& Pawn && FVector::DistSquared(Pawn->GetActorLocation(), GetOwner()->GetActorLocation()) <= FMath::Square(MaxVisibleDistance);
	if (GetVisibleFlag() != bShow)
	{
		SetVisibility(bShow);
		UpdateWidget();
	}

	// 屏幕层维护投影位置，距离和联动状态由定时器、事件更新。
	SetComponentTickEnabled(false);
}

FText UMiniNpcNameplateComponent::ResolveDisplayName() const
{
	if (const UMiniInteractableComponent* Interactable = GetOwner()->FindComponentByClass<UMiniInteractableComponent>())
	{
		const FText Name = Interactable->GetDisplayName();
		if (!Name.IsEmpty())
		{
			return Name;
		}
	}

	return GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>()->GetNpcDisplayName(Schedule->NpcTag);
}
