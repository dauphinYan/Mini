#pragma once

#include "Components/ActorComponent.h"
#include "Data/World/MiniWorldTypes.h"
#include "Engine/EngineTypes.h"
#include "MiniNpcScheduleComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMiniNpcResolvedStateApplied, const FMiniNpcResolvedState&);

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
	/** 日程应用后通知 */
	FOnMiniNpcResolvedStateApplied OnResolvedStateApplied;

	// 所属角色标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "NPC"))
	FGameplayTag NpcTag;

private:
	FMiniNpcResolvedState CurrentResolvedState;

	bool bInitialCollisionEnabled = false;

	bool bInitialTickEnabled = false;

	bool bInitialMovementTickEnabled = false;

	TEnumAsByte<EMovementMode> InitialMovementMode = MOVE_None;

	uint8 InitialCustomMovementMode = 0;
};
