#include "Gameplay/MiniFlowPoint.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Quest/MiniQuestSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"

#define LOCTEXT_NAMESPACE "MiniFlowPoint"

AMiniFlowPoint::AMiniFlowPoint()
{
	PointRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PointRoot"));
	SetRootComponent(PointRoot);
}

FText AMiniFlowPoint::GetInteractionPrompt() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UMiniTimeSubsystem* Time = GameInstance->GetSubsystem<UMiniTimeSubsystem>();
	switch (Action)
	{
	case EMiniFlowAction::Rest:
	{
		const FMiniRestPreview Preview = Time->CalculateRestPreview();
		if (Preview.bCanRest)
		{
			return FText::Format(LOCTEXT("Rest", "E  休息（{0} 小时）"), FText::AsNumber(Preview.CostHours));
		}
		return Time->IsFinalFestivalNight() ? LOCTEXT("FinalNight", "请前往广场参加灯火祭") : FText::GetEmpty();
	}
	case EMiniFlowAction::Festival:
		return Time->IsFinalFestivalNight() ? LOCTEXT("Festival", "E  参加灯火祭") : FText::GetEmpty();
	case EMiniFlowAction::QuestObject:
	{
		const UMiniQuestSubsystem* Quest = GameInstance->GetSubsystem<UMiniQuestSubsystem>();
		const FGameplayTag QuestTag = Quest->FindQuestForExecutionObject(ObjectTag);
		if (Quest->CanCompleteQuest(QuestTag))
		{
			const FMiniQuestDefinition* Definition = Quest->GetQuestDefinition(QuestTag);
			return FText::Format(LOCTEXT("Execute", "E  {0}（{1} 小时）"),
				Definition->DisplayName, FText::AsNumber(Definition->ExecutionCostHours));
		}
		if (QuestTag.IsValid() && Quest->GetQuestState(QuestTag) == EMiniQuestState::NotAccepted)
		{
			return LOCTEXT("Unaccepted", "先向村民接取任务");
		}
		break;
	}
	}
	return FText::GetEmpty();
}

void AMiniFlowPoint::Interact() const
{
	UMiniGameFlowSubsystem* Flow = GetWorld()->GetSubsystem<UMiniGameFlowSubsystem>();
	if (Flow->IsGameplayInputLocked() || Flow->IsBusy())
	{
		return;
	}

	switch (Action)
	{
	case EMiniFlowAction::Rest:
		Flow->RequestRestToNextPeriod();
		break;
	case EMiniFlowAction::Festival:
		Flow->RequestTriggerFestivalEnding();
		break;
	case EMiniFlowAction::QuestObject:
	{
		const UMiniQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UMiniQuestSubsystem>();
		Flow->RequestExecuteQuest(Quest->FindQuestForExecutionObject(ObjectTag));
		break;
	}
	}
}

bool AMiniFlowPoint::IsInRange(const FVector& PlayerLocation) const
{
	return (!TargetActor || !TargetActor->IsHidden())
		&& FVector::DistSquared2D(GetActorLocation(), PlayerLocation) <= FMath::Square(InteractionRadius)
		&& FMath::Abs(GetActorLocation().Z - PlayerLocation.Z) <= 180.0;
}

#undef LOCTEXT_NAMESPACE
