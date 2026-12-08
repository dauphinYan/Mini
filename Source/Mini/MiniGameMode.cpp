// Copyright Epic Games, Inc. All Rights Reserved.

#include "MiniGameMode.h"
#include "MiniCharacter.h"
#include "UObject/ConstructorHelpers.h"

AMiniGameMode::AMiniGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
