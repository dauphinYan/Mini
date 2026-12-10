#pragma once

#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "MiniEnvironmentController.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class ASkyLight;
struct FMiniEnvironmentPresetParams;
struct FMiniEnvironmentResolvedState;

UCLASS()
class MINI_API AMiniEnvironmentController : public AActor
{
	GENERATED_BODY()

public:
	// 应用环境
	void ApplyEnvironmentState(const FMiniEnvironmentResolvedState& EnvState, const FMiniEnvironmentPresetParams& PresetParams);

public:
	// 主方向光
	UPROPERTY(EditInstanceOnly, Category = "World")
	TObjectPtr<ADirectionalLight> SunLight;

	// 场景天光
	UPROPERTY(EditInstanceOnly, Category = "World")
	TObjectPtr<ASkyLight> SkyLight;

	// 场景高度雾
	UPROPERTY(EditInstanceOnly, Category = "World")
	TObjectPtr<AExponentialHeightFog> HeightFog;

	// 后处理体积
	UPROPERTY(EditInstanceOnly, Category = "World")
	TObjectPtr<APostProcessVolume> PostProcessVolume;

	// 降雨粒子组件
	UPROPERTY(EditInstanceOnly, Category = "World", meta = (UseComponentPicker, AllowAnyActor, AllowedClasses = "/Script/Engine.FXSystemComponent"))
	FComponentReference RainFxComponent;

	// 祭典粒子组件
	UPROPERTY(EditInstanceOnly, Category = "World", meta = (UseComponentPicker, AllowAnyActor, AllowedClasses = "/Script/Engine.FXSystemComponent"))
	FComponentReference FestivalFxComponent;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
