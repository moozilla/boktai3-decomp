#ifndef GUARD_WOODEN_CRATE_H
#define GUARD_WOODEN_CRATE_H

#include "engine/video/display_sequence.h"
#include "scene/collision/contact_position.h"
#include "scene/collision/contact_collider.h"
#include "engine/task.h"

struct WoodenCrate {
    u32 flags;
    u8 pad4[3];
    u8 priority;
    u8 pad8[4];
    void *drawable;
    u16 frame;
    u8 pad12[10];
    struct ContactPosition position;
    u8 pad24[8];
    struct DisplaySequenceState animation;
    u8 resource[0x1C];
    struct ContactPosition origin;
    struct ContactCollider collider; /* responseValue counts the hit cooldown */
    u32 name, toggleScript, releaseScript;
    u8 padC0[4];
    u16 state, index, crateFlags;
    s16 palette;
    u8 sequenceFlags, flashTimer;
    u16 originalFlags, triggerTime, triggerCount;
    u8 changed, shakeTimer;
};

struct WoodenCrateManager {
    struct Task task;
    void *animationData;
    struct WoodenCrate slots[12];
    u32 used;
};

static inline u8 WoodenCrateManager_IsSlotUsed(struct WoodenCrateManager *manager, s32 i)
{
    if (manager->used & (1 << i))
        return TRUE;
    return FALSE;
}

typedef char WoodenCrateSizeCheck[sizeof(struct WoodenCrate) == 0xD8 ? 1 : -1];

#endif
