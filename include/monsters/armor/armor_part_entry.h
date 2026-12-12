#ifndef GUARD_ARMOR_PART_ENTRY_H
#define GUARD_ARMOR_PART_ENTRY_H

#include "monsters/armor/armor_part_queue.h"

/* Consume the pending action and restart the part's motion phase. */
static inline u8 ArmorLaunchPart_TakeEntry(struct ArmorLaunchPart *part)
{
    s32 one = 1;
    u8 old = part->flags;
    if (old & one) {
        s32 value = ~1;
        value &= old;
        part->flags = value;
        part->motionPhase = 0;
        return 1;
    }
    return 0;
}

#endif
