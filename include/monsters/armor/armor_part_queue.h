#ifndef GUARD_ARMOR_PART_QUEUE_H
#define GUARD_ARMOR_PART_QUEUE_H

#include "global.h"

/* Partial views of the three embedded Armor parts. */
struct ArmorLaunchPosition {
    s16 x, y, z, pad;
};
struct ArmorLaunchPart {
    u8 unk_00[0x1C];
    struct ArmorLaunchPosition position;
    u8 unk_24[0x119 - 0x24];
    u8 flags;
    u8 unk_11A[4];
    u8 active, action;
    u8 unk_120[0x12E - 0x120];
    u8 motionPhase;
    u8 unk_12F[0x134 - 0x12F];
    struct ArmorLaunchPosition target;
    u8 unk_13C[0x1D0 - 0x13C];
    void (*update)(struct ArmorLaunchPart *);
    u8 unk_1D4[0x1E4 - 0x1D4];
};
struct ArmorLaunchState {
    u8 flags, unk_01[4], active, action;
    u8 unk_07[0x1E4 - 7];
};
struct ArmorLaunchPositionSlot {
    struct ArmorLaunchPosition position;
    u8 unk_08[0x1E4 - 8];
};
struct ArmorLaunchGroup {
    struct ArmorLaunchPart parts[3];
    struct ArmorLaunchPosition position;
    u8 unk_5B4[0x5C3 - 0x5B4];
    u8 count, activeCount;
};
typedef char ArmorLaunchPartSize[(sizeof(struct ArmorLaunchPart) == 0x1E4) ? 1 : -1];
typedef char ArmorLaunchGroupSize[(sizeof(struct ArmorLaunchGroup) == 0x5C8) ? 1 : -1];

/* Activate a part, signal its next action, and count it in the group. */
#define ARMOR_QUEUE_PART_ACTION(state_, next_, active_, bit_, count_) \
    do { \
        u8 pending = (bit_); \
        (state_)->active = (active_); \
        (state_)->action = (next_); \
        (state_)->flags = pending | (state_)->flags; \
        ++*(count_); \
    } while (0)

/* Set a part's next action and mark it active. */
static inline void ArmorLaunchState_SetAction(struct ArmorLaunchState *state, u8 active, u8 action)
{
    state->active = active;
    state->action = action;
    state->flags |= active;
}

static inline void ArmorLaunchGroup_QueuePart(struct ArmorLaunchGroup *group,
                                              struct ArmorLaunchState *state, u8 action)
{
    ARMOR_QUEUE_PART_ACTION(state, action, 1, 1, &group->activeCount);
}

/* Take flag bits from a part: if any is set, clear them and restart its motion phase. */
static inline u8 ArmorLaunchPart_TakeFlags(struct ArmorLaunchPart *part, u32 mask)
{
    u8 flags = part->flags;
    if (flags & mask) {
        u32 kept = ~mask;
        kept &= flags;
        part->flags = kept;
        part->motionPhase = 0;
        return TRUE;
    }
    return FALSE;
}

/* A part queued by ARMOR_QUEUE_PART_ACTION (flags bit 0) starts its next motion. */
static inline u8 ArmorLaunchPart_TakeQueued(struct ArmorLaunchPart *part)
{
    return ArmorLaunchPart_TakeFlags(part, 1);
}

#endif
