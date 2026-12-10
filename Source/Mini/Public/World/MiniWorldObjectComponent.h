#pragma once

#include "Components/ActorComponent.h"
#include "Data/World/MiniWorldTypes.h"
#include "MiniWorldObjectComponent.generated.h"

class UFXSystemComponent;
class ULightComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup = (Mini), meta = (BlueprintSpawnableComponent))
class MINI_API UMiniWorldObjectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// 应用物件态
	void ApplyResolvedState(const FMiniWorldObjectResolvedState& State);

public:
	// 所属物件标记
	UPROPERTY(EditAnywhere, Category = "World", meta = (Categories = "WorldObject"))
	FGameplayTag ObjectTag;

	// 隐藏关闭碰撞
	UPROPERTY(EditAnywhere, Category = "World")
	bool bDisableCollisionWhenHidden = true;

	// 发光材质槽号
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin = "-1"))
	int32 EmissiveMaterialSlotIndex = INDEX_NONE;

	// 发光参数名
	UPROPERTY(EditAnywhere, Category = "World")
	FName EmissiveParameterName = TEXT("EmissiveIntensity");

	// 点亮发光强度
	UPROPERTY(EditAnywhere, Category = "World")
	float LitEmissiveIntensity = 5.0f;

	// 熄灭发光强度
	UPROPERTY(EditAnywhere, Category = "World")
	float UnlitEmissiveIntensity = 0.0f;

private:
	void CacheManagedSubComponents();

private:
	TArray<TWeakObjectPtr<ULightComponent>> ManagedLights;

	TArray<TWeakObjectPtr<UFXSystemComponent>> ManagedFxComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> EmissiveDynamicMaterials;

	bool bInitialCollisionEnabled = false;
};
