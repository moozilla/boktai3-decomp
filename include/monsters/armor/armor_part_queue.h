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
/* One launchable Armor part (an Earth Armor fist, a Flame Armor flame, ...): a sprite, an attack
 * collider at 0x48 and a body collider at 0x9C, a motion record and the update callback the
 * part's motion chain swaps (Armor_UpdatePart runs it). */
struct ArmorLaunchPart {
    u32 spriteFlags;
    u8 unk_04[2];
    u8 rotation, unk_07;
    s8 stretchX, stretchY; /* 64 = unstretched */
    u8 unk_0A[2];
    struct SpriteRenderResource *spriteResource;
    u8 unk_10[0xC];
    struct ContactPosition position;
    u8 unk_24[0x2A];
    /* 0x48: the attack collider (struct ContactCollider); only these members are named yet. */
    u16 attackFlags;
    u8 unk_50[2];
    u16 attackContactFlags;
    u8 unk_54[0x10];
    struct ContactPosition attackBounds;
    struct PackedContactVector attackPosition;
    u8 unk_74[0x28];
    struct ContactCollider bodyCollider;
    u8 unk_F0[2];
    s16 velocityY; /* the rebound's vertical speed (30 on landing) */
    u8 unk_F4[6];
    u16 unknownFA; /* 1 at creation; the spin and stretch starters read it */
    u8 unk_FC[4];
    s16 velocityX; /* per-update displacement while the part drifts back */
    u16 unk_102;
    s16 velocityZ;
    u8 unk_106[4];
    s16 health;
    u8 unk_10C[0xC];
    u8 index, flags;
    u8 direction;
    u8 unk_11B[3];
    u8 active, action;
    u8 unk_120[6];
    u16 returnTicks;  /* updates between velocity damping steps */
    s16 paletteTimer; /* hit palette restoration delay */
    u8 unk_12A[2];
    u8 blinkElapsed, blinkDuration, motionPhase;
    u8 unk_12F[0x134 - 0x12F];
    struct ArmorLaunchPosition target;  /* where the current motion segment ends */
    struct ArmorLaunchPosition start;   /* where it began */
    struct ArmorLaunchPosition delta;   /* target - start */
    struct ArmorLaunchPosition offset;  /* the starting offset from the group's position */
    struct ArmorLaunchPosition scratch; /* a correction vector, then an owner-position snapshot */
    struct ArmorLaunchGroup *parent;
    u8 shadow[0x6C];
    void (*paletteCallback)(struct ArmorLaunchPart *);
    void (*update)(struct ArmorLaunchPart *);
    u16 frameCounter; /* 20 at creation; the bobbing acts every fourth value */
    s16 timer;
    u8 targetRotation;
    u8 angle;
    s8 turnDirection;
    u8 done;
    u8 unk_1DC;
    s8 spinStep; /* added to rotation each update */
    s8 stretchDeltaX, stretchDeltaY;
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
    u8 unk_5BE[4];
    u8 tick; /* advances once per group update */
    u8 count, activeCount, baseAngle;
};
typedef char ArmorLaunchPartSize[(sizeof(struct ArmorLaunchPart) == 0x1E4) ? 1 : -1];
typedef char ArmorLaunchGroupSize[(sizeof(struct ArmorLaunchGroup) == 0x5C8) ? 1 : -1];

/* ArmorLaunchPart.action: index into sArmorPartStateCallbacks (Armor_UpdatePart). */
enum ArmorPartAction {
    ARMOR_PART_ACTION_STRETCH = 0,  /* Armor_InitPartStretch: stretch out, then orbit */
    ARMOR_PART_ACTION_ORBIT = 1,    /* Armor_StartPartOrbitMotion: circle the Armor */
    ARMOR_PART_ACTION_SPIN = 2,     /* Armor_StartPartSpinMotion */
    ARMOR_PART_ACTION_RETURN = 3,   /* Armor_StartPartReturnMotion */
    ARMOR_PART_ACTION_APPROACH = 4, /* Armor_StartPartApproachMotion: fly at the player */
    ARMOR_PART_ACTION_FLASH = 5,    /* Armor_UpdatePartFlash: blink out */
    ARMOR_PART_ACTION_DESCENT = 6,  /* Armor_InitPartDescent: fall onto the player */
};

/* Set a part's active state and queue its next action. */
static inline void ArmorLaunchPart_QueueAction(struct ArmorLaunchPart *part, u8 active, u8 action)
{
    u8 one;
    part->active = active;
    part->action = action;
    one = 1;
    part->flags = one | part->flags;
}

/* Activate a part, signal its next action, and count it in the group. */
#define ARMOR_QUEUE_PART_ACTION(state_, next_, active_, bit_, count_)                              \
    do {                                                                                           \
        u8 pending = (bit_);                                                                       \
        (state_)->active = (active_);                                                              \
        (state_)->action = (next_);                                                                \
        (state_)->flags = pending | (state_)->flags;                                               \
        ++*(count_);                                                                               \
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
