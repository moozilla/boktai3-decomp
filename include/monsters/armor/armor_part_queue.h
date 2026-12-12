#ifndef GUARD_ARMOR_PART_QUEUE_H
#define GUARD_ARMOR_PART_QUEUE_H

#include "engine/math/scene_vec.h"
#include "scene/collision/contact_collider.h"
#include "scene/collision/packed_contact_vector.h"

/* The three embedded Armor parts and their action state. */
struct ArmorLaunchPosition {
    s16 x, y, z, pad;
};
struct ArmorLaunchGroup;
struct SpriteRenderResource;
struct ArmorLaunchPart {
    u32 spriteFlags;
    u8 unk_04[2];
    u8 rotation, unk_07;
    s8 stretchX, stretchY;
    u8 unk_0A[2];
    struct SpriteRenderResource *spriteResource;
    u8 unk_10[0xC];
    struct SceneVec position;
    u8 unk_24[0x2A];
    u16 attackFlags;
    u8 unk_50[2];
    u16 attackContactFlags;
    u8 unk_54[0x10];
    struct ContactPosition attackBounds;
    struct PackedContactVector attackPosition;
    u8 unk_74[0x28];
    struct ContactCollider bodyCollider;
    u8 unk_F0[0x1A];
    s16 health;
    u8 unk_10C[0xC];
    u8 index, flags;
    u8 unk_11A[4];
    u8 active, action;
    u8 unk_120[0xC];
    u8 blinkElapsed, blinkDuration, motionPhase;
    u8 unk_12F[0x134 - 0x12F];
    struct ArmorLaunchPosition target;
    u8 unk_13C[0x20];
    struct ArmorLaunchGroup *parent;
    u8 shadow[0x6C];
    u8 unk_1CC[4];
    void (*update)(struct ArmorLaunchPart *);
    u8 unk_1D4[5];
    u8 angle;
    s8 turnDirection;
    u8 unk_1DB[4];
    s8 stretchDeltaY;
    u8 unk_1E0[4];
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
    u8 unk_5B4[4];
    u16 initialHealth;
    u8 unk_5BA[2];
    u16 palette;
    u8 unk_5BE[5];
    u8 count, activeCount, baseAngle;
};
typedef char ArmorLaunchPartSize[(sizeof(struct ArmorLaunchPart) == 0x1E4) ? 1 : -1];
typedef char ArmorLaunchGroupSize[(sizeof(struct ArmorLaunchGroup) == 0x5C8) ? 1 : -1];

enum { ARMOR_PART_ENTRY_PENDING = 1 };

enum {
    ARMOR_PART_ACTION_ORBIT = 1,
    ARMOR_PART_ACTION_FLASH = 5,
};

/* Set a part's active state and queue its next action. */
static inline void ArmorLaunchPart_QueueAction(struct ArmorLaunchPart *part, u8 active, u8 action)
{
    u8 entryFlags;
    part->active = active;
    part->action = action;
    entryFlags = ARMOR_PART_ENTRY_PENDING;
    entryFlags |= part->flags;
    part->flags = entryFlags;
}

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

#endif
