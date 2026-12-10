#include "Data/Quest/MiniQuestSettings.h"

#if WITH_EDITOR
FText UMiniQuestSettings::GetSectionText() const
{
	return NSLOCTEXT("MiniQuest", "SettingsDisplayName", "Mini Quest Settings");
}
#endif
