#pragma once

#include "Character/MiniCharacterBase.h"
#include "GameplayTagContainer.h"
#include "MiniNpcCharacter.generated.h"

class UMiniInteractableComponent;
class UMiniNpcScheduleComponent;
class UWidgetComponent;
struct FMiniNpcResolvedState;

UCLASS(config = Game)
class MINI_API AMiniNpcCharacter : public AMiniCharacterBase
{
	GENERATED_BODY()

public:
	AMiniNpcCharacter();

public:
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void PostInitializeComponents() override;

	virtual void BeginPlay() override;

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void SyncNpcTags();

	void HandleNpcStateApplied(const FMiniNpcResolvedState& State);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMiniNpcScheduleComponent> ScheduleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMiniInteractableComponent> InteractableComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> NameplateWidgetComponent;

	/** 统一角色标签 */
	UPROPERTY(EditAnywhere, Category = "NPC", meta = (Categories = "NPC"))
	FGameplayTag NpcTag;
};
