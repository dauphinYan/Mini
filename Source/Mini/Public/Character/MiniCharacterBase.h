#pragma once

#include "GameFramework/Character.h"
#include "MiniCharacterBase.generated.h"

UCLASS(Abstract, config = Game)
class MINI_API AMiniCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AMiniCharacterBase();
};
