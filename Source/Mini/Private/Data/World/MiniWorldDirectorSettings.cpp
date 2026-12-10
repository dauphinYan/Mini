#include "Data/World/MiniWorldDirectorSettings.h"

#if WITH_EDITOR
FText UMiniWorldDirectorSettings::GetSectionText() const
{
	return NSLOCTEXT("MiniWorld", "SettingsDisplayName", "Mini World Director Settings");
}
#endif
