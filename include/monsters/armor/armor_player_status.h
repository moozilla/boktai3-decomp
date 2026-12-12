#ifndef GUARD_ARMOR_PLAYER_STATUS_H
#define GUARD_ARMOR_PLAYER_STATUS_H

#include "global.h"

extern u32 gPlayerSlotStatus[4];

/* Player slot zero can hold Armor actions and defeat completion. */
static inline u32 Armor_IsPlayerSlotActionBlocked(void)
{
    u32 mask = 4;
    return gPlayerSlotStatus[0] & mask;
}

#endif
