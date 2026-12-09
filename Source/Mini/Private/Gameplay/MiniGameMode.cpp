// Copyright Epic Games, Inc. All Rights Reserved.

#include "Gameplay/MiniGameMode.h"
#include "UObject/ConstructorHelpers.h"

AMiniGameMode::AMiniGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
