#ifndef GUARD_VANARGAND_HEAD_COOLDOWN_H
#define GUARD_VANARGAND_HEAD_COOLDOWN_H

#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "scene/collision/contact_collider.h"

/* damage plus damage / 2^shift: the stronger hits in bright sunlight. */
static inline u16 VanargandHead_AddFraction(u16 damage, u32 shift)
{
    return damage + ((s16)damage >> shift);
}

#endif
