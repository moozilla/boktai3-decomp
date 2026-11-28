#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

u8 Vanargand_IsEitherComponentFlag40Set(struct VanargandAttackPair *pair)
{
    u32 mask = 0x40;
    if ((pair->halves[0].actionFlags & mask) || (pair->halves[1].actionFlags & mask))
        return 1;
    return 0;
}
