#ifndef GUARD_ARMOR_PART_ENTRY_H
#define GUARD_ARMOR_PART_ENTRY_H

#include "monsters/armor/armor_part_queue.h"

/* Consume the pending action and restart the part's motion phase. */
static inline u8 ArmorLaunchPart_TakeEntry(struct ArmorLaunchPart *part)
{
    u32 pending = ARMOR_PART_ENTRY_PENDING;
    u8 flags = part->flags;

    pending &= flags;
    if (pending) {
        u32 remaining = ~ARMOR_PART_ENTRY_PENDING;
        remaining &= flags;
        part->flags = remaining;
        part->motionPhase = 0;
        return 1;
    }
    return 0;
}

#endif
