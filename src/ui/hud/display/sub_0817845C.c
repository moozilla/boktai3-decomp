#include "global.h"
#include "engine/ram.h"
void Hud_DrawStoredEnergyGauge(struct SceneHudState *, s32);

void sub_0817845C(void)
{
    if (gFieldHud != NULL)
        Hud_DrawStoredEnergyGauge(gFieldHud, 2);
}
