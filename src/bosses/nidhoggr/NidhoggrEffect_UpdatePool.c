#include "global.h"
#include "engine/math/scene_vec.h"
#include "engine/ram.h"
struct PanelEffectSlot {
    void *update, *onComplete;
    u8 unknown8[0x64];
};
struct PanelMotion {
    struct ContactPosition *anchor;
    struct ContactPosition delta;
    u8 unknown180, tick;
    u8 unknown182[6];
};
struct PanelCollisionSlot {
    void *update, *onComplete;
    u8 unknown8[0x38];
    struct ContactPosition position;
    u8 unknown48[0x84];
    u8 colliderCC[0x54], collider120[0x54];
    struct PanelMotion motion;
};
struct PanelEffectPool {
    struct PanelEffectSlot small[24];
    u32 smallMask;
    struct PanelCollisionSlot large[48];
    u32 largeMask[2];
    void *resource;
};
s32 Callback_InvokeActor(void *, void *);
void Collider_SetPosition(void *, void *, u32);
void Collider_Refresh(void *);
// confidence=low: dispatches two effect pools and advances live collision-effect positions.
static inline void NidhoggrEffect_InvokeCallback(void *slot, void *callback)
{
    if (callback)
        Callback_InvokeActor(slot, callback);
}

static inline void RefreshCollisionSlots(struct PanelCollisionSlot *large,
                                         struct ContactPosition *position, s32 remaining)
{
    if (!((gSceneEffectPalettePhase ^ remaining) & 1)) {
        Collider_SetPosition(large->colliderCC, position, 0);
        Collider_SetPosition(large->collider120, position, 0);
        Collider_Refresh(large->colliderCC);
    }
}
static inline struct ContactPosition *UpdatePosition(struct PanelCollisionSlot *large,
                                                     struct PanelMotion *motion,
                                                     struct ContactPosition *position)
{
    struct ContactPosition *anchor = motion->anchor;
    if (anchor) {
        position->x = anchor->x + motion->delta.x;
        position->y = anchor->y + motion->delta.y;
        position->z = anchor->z + motion->delta.z;
        return &large->position;
    }
    position->x += motion->delta.x;
    position->y += motion->delta.y;
    position->z += motion->delta.z;
    return &large->position;
}
void NidhoggrEffect_UpdatePool(struct PanelEffectPool *pool)
{
    struct PanelEffectSlot *small = pool->small;
    u32 mask = 1;
    s32 remaining = 24;
    s32 index;
    struct PanelCollisionSlot *large;
    struct PanelMotion *motion;
    struct ContactPosition *position;
    u32 stride = sizeof(*large);
    for (; remaining > 0; remaining--, small++, mask <<= 1) {
        NidhoggrEffect_InvokeCallback(small, small->update);
        if (!small->update)
            pool->smallMask &= ~mask;
    }
    large = pool->large;
    remaining = 48;
    index = 0;
    motion = &large->motion;
    position = &large->position;
    do {
        NidhoggrEffect_InvokeCallback(large, large->update);
        if (!large->update) {
            s32 word = index >> 5;
            s32 bit = (index & 31);
            pool->largeMask[word] &= ~(1 << bit);
        } else {
            struct ContactPosition *updated = UpdatePosition(large, motion, position);
            RefreshCollisionSlots(large, updated, remaining);
            motion->tick++;
        }
        remaining--;
        motion = (struct PanelMotion *)((u8 *)motion + stride);
        position = (struct ContactPosition *)((u8 *)position + stride);
        large = (struct PanelCollisionSlot *)((u8 *)large + stride);
        index++;
    } while (remaining > 0);
}
