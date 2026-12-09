#include "Data/Time/MiniTimeSettings.h"

#if WITH_EDITOR
FText UMiniTimeSettings::GetSectionText() const
{
	return NSLOCTEXT("MiniTime", "SettingsDisplayName", "Mini Time Settings");
}
#endif
