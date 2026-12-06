#include "global.h"
#include "engine/ram.h"
// calls Hud_DrawStoredEnergyGauge(gFieldHud 2) when a field HUD exists
void Hud_DrawStoredEnergyGauge(struct SceneHudState *, s32);

void Hud_RedrawStoredEnergyGauge(void)
{
    if (gFieldHud != NULL)
        Hud_DrawStoredEnergyGauge(gFieldHud, 2);
}
