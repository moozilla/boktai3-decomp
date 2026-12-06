#include "global.h"
// zeros the three accumulated consumable effect values at 0x48B0
void PauseInventory_ClearConsumableEffects(u8 *p)
{
    u16 z = 0;
    s32 i = 2;
    u16 *q = (u16 *)(p + 0x48B4);
    do {
        *q = z;
        q--;
        i--;
    } while (i >= 0);
}
