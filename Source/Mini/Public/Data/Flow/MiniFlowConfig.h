#pragma once

#include "Data/Flow/MiniFlowTypes.h"
#include "Engine/DataAsset.h"
#include "MiniFlowConfig.generated.h"

UCLASS()
class MINI_API UMiniFlowConfig : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	// 校验资产
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

public:
	// 计算结局
	bool ResolveEnding(int32 CompletedKeyQuests, int32 TotalKeyQuests, FMiniEndingResult& OutResult) const;

	// 校验配置
	bool HasValidDefinitions() const;

private:
	void CollectDefinitionErrors(TArray<FText>& OutErrors) const;

public:
	// 转场时长
	UPROPERTY(EditAnywhere, Category = "Transition")
	FMiniTransitionTimingConfig TransitionTiming;

	// 结局分档
	UPROPERTY(EditAnywhere, Category = "Ending")
	TArray<FMiniEndingTierConfig> EndingTiers;
};
