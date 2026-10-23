#include "global.h"

void ScenePanelEffect_UpdatePool(u8 *);

u32 ScenePanelEffect_UpdateTask(u8 *p)
{
    ScenePanelEffect_UpdatePool(p + 0x18);
    return 0;
}
