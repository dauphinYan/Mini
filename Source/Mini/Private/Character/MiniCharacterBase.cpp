#include "Character/MiniCharacterBase.h"
#include "Components/CapsuleComponent.h"

AMiniCharacterBase::AMiniCharacterBase()
{
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
}
