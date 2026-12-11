#include "Data/Interaction/MiniDialogueSettings.h"

#if WITH_EDITOR
FText UMiniDialogueSettings::GetSectionText() const
{
	return NSLOCTEXT("MiniDialogue", "SettingsName", "Mini Dialogue Settings");
}
#endif
