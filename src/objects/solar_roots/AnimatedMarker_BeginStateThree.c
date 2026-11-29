#include "objects/solar_roots/solar_root.h"

void AnimatedMarker_BeginStateThree(struct SolarRootEntry *entry)
{
    SolarRoot_SetUpdate(entry, SolarRoot_RevealWhenCellVacant);
    SolarRoot_SetState(entry, SOLAR_ROOT_STATE_HIDDEN);
}
