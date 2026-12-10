#include "World/MiniNpcAnchorPoint.h"
#include "Components/ArrowComponent.h"
#include "Engine/World.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

AMiniNpcAnchorPoint::AMiniNpcAnchorPoint()
{
	UArrowComponent* Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Facing"));
	SetRootComponent(Arrow);
}

void AMiniNpcAnchorPoint::BeginPlay()
{
	Super::BeginPlay();

	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->RegisterAnchorPoint(this);
	}
}

void AMiniNpcAnchorPoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->UnregisterAnchorPoint(this);
	}

	Super::EndPlay(EndPlayReason);
}
