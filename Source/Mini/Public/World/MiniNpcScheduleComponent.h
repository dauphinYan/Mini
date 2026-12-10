#pragma once

#include "Components/ActorComponent.h"
#include "Data/World/MiniWorldTypes.h"
#include "MiniNpcScheduleComponent.generated.h"

UCLASS(ClassGroup = (Mini), meta = (BlueprintSpawnableComponent))
class MINI_API UMiniNpcScheduleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// 应用日程
	void ApplyResolvedState(const FMiniNpcResolvedState& State, const FTransform* TargetTransform);

public:
	// 查询日程
	const FMiniNpcResolvedState& GetCurrentResolvedState() const { return CurrentResolvedState; }

public:
	// 所属角色标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "NPC"))
	FGameplayTag NpcTag;

private:
	FMiniNpcResolvedState CurrentResolvedState;

	bool bInitialCollisionEnabled = false;

	bool bInitialTickEnabled = false;
};
