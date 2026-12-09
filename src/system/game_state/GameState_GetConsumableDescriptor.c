#include "global.h"
extern u8 gConsumableDefinitions[][16];
u8 *GameState_GetConsumableDescriptor(u32 x)
{
    if (x > 0x2f)
        return 0;
    return gConsumableDefinitions[x];
}
