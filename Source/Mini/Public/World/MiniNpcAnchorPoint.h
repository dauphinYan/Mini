#pragma once

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "MiniNpcAnchorPoint.generated.h"

UCLASS()
class MINI_API AMiniNpcAnchorPoint : public AActor
{
	GENERATED_BODY()

public:
	AMiniNpcAnchorPoint();

public:
	// 锚点位置标记
	UPROPERTY(EditInstanceOnly, Category = "World", meta = (Categories = "Location"))
	FGameplayTag LocationTag;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
