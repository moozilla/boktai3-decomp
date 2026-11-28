#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

s32 Vanargand_GetComponentWithFlag10(struct VanargandAttackPair *pair)
{
    u32 mask = 0x10;
    if (pair->halves[0].actionFlags & mask)
        return 0;
    if (pair->halves[1].actionFlags & mask)
        return 1;
    return -1;
}
