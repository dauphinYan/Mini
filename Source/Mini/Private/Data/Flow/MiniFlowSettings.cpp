#include "Data/Flow/MiniFlowSettings.h"

#if WITH_EDITOR
FText UMiniFlowSettings::GetSectionText() const
{
	return NSLOCTEXT("MiniFlow", "SettingsDisplayName", "Mini Flow Settings");
}
#endif
