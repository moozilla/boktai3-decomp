#ifndef GUARD_MONSTERS_ARMOR_SPINNING_APPROACH_CHAIN_H
#define GUARD_MONSTERS_ARMOR_SPINNING_APPROACH_CHAIN_H

#include "global.h"
#include "monsters/armor/armor_part_queue.h"

/* The part motion chain (0818D754 -> D8E0 -> D960 -> DB10, spinning_approach.c, and its
 * return and damage neighbors) works on struct ArmorLaunchPart, the Armor's launchable part. */

/* Mark the part active with its next action, as ArmorLaunchState_SetAction does. */
static inline void ArmorLaunchPart_SetAction(struct ArmorLaunchPart *part, u8 active, u8 action)
{
    part->active = active;
    part->action = action;
    part->flags |= active;
}

/* Packed temporary owner displacement used by the final motion segment. */
struct Motion0818Displacement {
    u32 x : 16;
    s32 y : 16;
    u32 z : 16;
};

#endif
