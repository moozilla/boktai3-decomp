#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

/* The half that holds the player, or -1: half action flag 0x10, set by the half's reach
 * (VanargandCombat_UpdatePlayerApproach) once the player is within reach. Measured (bank 0070):
 * set only in the grabs that caught the player. */
s32 VanargandPair_FindGrabbingHalf(struct VanargandAttackPair *pair)
{
    u32 mask = 0x10;
    if (pair->halves[0].actionFlags & mask)
        return 0;
    if (pair->halves[1].actionFlags & mask)
        return 1;
    return -1;
}
