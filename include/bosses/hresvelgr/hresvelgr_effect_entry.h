#ifndef GUARD_HRESVELGR_EFFECT_ENTRY_H
#define GUARD_HRESVELGR_EFFECT_ENTRY_H

#include "effects/shadows/scaled_shadow_types.h"
#include "engine/video/display_sequence.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_collider.h"

struct MotionEntry;

/* Homing shots in gEffectPoolManager. Field names are tentative. */
struct HresvelgrEffectEntry {
    struct DisplaySequenceSprite sprite;
    struct DisplaySequenceState animation;
    struct ContactCollider collider;
    u8 unknown90[0x54];
    struct ContactPosition velocity;
    struct ScaledShadow shadow;
    u8 frame, speed, trailCount;
    u8 unknown15B[3];
    u16 lifetime, initialLifetime; /* Nonzero lifetime marks a shot in flight. */
    u8 turnShift, heading;
    s16 homingInterval;
    u8 unknown166[2];
    struct MotionEntry *trails[4];
};

struct HresvelgrEffectManager {
    struct Task task;
    struct SpriteRenderResource graphics;
    void *sequence;
    u8 unknown38[4];
    u32 activeCount;
    u16 attack, force, invincibilityFrames;
    u8 unknown46[2];
    struct HresvelgrEffectEntry entries[3];
    u8 unknown4B0[8];
};

typedef char HresvelgrEffectEntrySizeCheck[sizeof(struct HresvelgrEffectEntry) == 0x178 ? 1 : -1];
typedef char
    HresvelgrEffectManagerSizeCheck[sizeof(struct HresvelgrEffectManager) == 0x4B8 ? 1 : -1];

static inline bool32 HresvelgrEffect_IsActive(const struct HresvelgrEffectEntry *entry)
{
    return entry->lifetime != 0;
}

struct HresvelgrEffectEntry *HresvelgrEffectPool_FindIdleActiveEntry(void);
void EffectEntry_Release(struct HresvelgrEffectEntry *);
void HresvelgrEffectPool_UpdateEntry(struct HresvelgrEffectManager *,
                                     struct HresvelgrEffectEntry *);
u32 Hresvelgr_GetHomingShotTargetAngle(const struct HresvelgrEffectEntry *,
                                       const struct ContactPosition *);
void HresvelgrEffectPool_AllocateEntry(const struct ContactPosition *, s32, s32, s32);
s32 HresvelgrEffectPool_CreateEntries(struct HresvelgrEffectManager *);
s32 HresvelgrEffectPool_Initialize(struct HresvelgrEffectManager *, s32, s32, s32);
void HresvelgrEffectPool_UpdateActiveEntries(void *);
void Hresvelgr_DestroyHomingShotPool(void *);
struct HresvelgrEffectManager *HresvelgrEffectPool_Create(s32, s32, s32);
void HresvelgrEffectPool_CreateEntry(const struct ContactPosition *, s32, s32, s32, u32);
void Hresvelgr_OnHomingShotCollision(struct ContactCollider *, struct ContactCollider *,
                                     struct HresvelgrEffectEntry *);

#endif
