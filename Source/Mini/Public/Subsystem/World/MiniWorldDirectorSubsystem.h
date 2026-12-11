#pragma once

#include "Data/World/MiniWorldTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "MiniWorldDirectorSubsystem.generated.h"

class AMiniEnvironmentController;
class AMiniNpcAnchorPoint;
class UMiniNpcScheduleComponent;
class UMiniWorldDirectorConfig;
class UMiniWorldObjectComponent;

UCLASS()
class MINI_API UMiniWorldDirectorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	virtual void Deinitialize() override;

public:
	// 批量刷新
	bool RefreshWorldPresentation(EMiniWorldRefreshReason Reason = EMiniWorldRefreshReason::FlowTransition);

	// 注册锚点
	void RegisterAnchorPoint(AMiniNpcAnchorPoint* Anchor);

	// 注销锚点
	void UnregisterAnchorPoint(AMiniNpcAnchorPoint* Anchor);

	// 注册角色
	void RegisterNpcComponent(UMiniNpcScheduleComponent* NpcComp);

	// 注销角色
	void UnregisterNpcComponent(UMiniNpcScheduleComponent* NpcComp);

	// 注册物件
	void RegisterWorldObjectComponent(UMiniWorldObjectComponent* ObjComp);

	// 注销物件
	void UnregisterWorldObjectComponent(UMiniWorldObjectComponent* ObjComp);

	// 注册环境
	void RegisterEnvironmentController(AMiniEnvironmentController* Controller);

	// 注销环境
	void UnregisterEnvironmentController(AMiniEnvironmentController* Controller);

public:
	// 查询快照
	const FMiniWorldPresentationSnapshot& GetCurrentSnapshot() const { return CurrentSnapshot; }

	/** 查询角色配置名 */
	FText GetNpcDisplayName(const FGameplayTag& NpcTag) const;

	// 查询角色态
	bool GetResolvedNpcState(const FGameplayTag& NpcTag, FMiniNpcResolvedState& OutState) const;

	// 查询物件态
	bool GetResolvedObjectState(const FGameplayTag& ObjectTag, FMiniWorldObjectResolvedState& OutState) const;

	// 查询区域
	bool IsNpcPresentInArea(const FGameplayTag& NpcTag, const FGameplayTag& AreaTag) const;

	// 配置有效
	bool HasValidConfig() const;

public:
	FOnMiniWorldPresentationRefreshed OnWorldPresentationRefreshed;

private:
	void HandleInitialSync();

	const AMiniNpcAnchorPoint* FindRequiredAnchor(const FMiniNpcResolvedState& State) const;

	void SyncNpc(UMiniNpcScheduleComponent& NpcComponent, const FMiniNpcResolvedState& State) const;

	const FMiniWorldPresentationSnapshot& GetSnapshotForRegistration() const;

private:
	UPROPERTY(Transient)
	TObjectPtr<const UMiniWorldDirectorConfig> DirectorConfig;

	TMap<FGameplayTag, TWeakObjectPtr<AMiniNpcAnchorPoint>> RegisteredAnchors;

	TMap<FGameplayTag, TWeakObjectPtr<UMiniNpcScheduleComponent>> RegisteredNpcs;

	TMultiMap<FGameplayTag, TWeakObjectPtr<UMiniWorldObjectComponent>> RegisteredObjects;

	TWeakObjectPtr<AMiniEnvironmentController> EnvironmentController;

	FMiniWorldPresentationSnapshot CurrentSnapshot;

	// 正应用快照
	const FMiniWorldPresentationSnapshot* PendingSnapshot = nullptr;

	FDelegateHandle InitialSyncHandle;
};
