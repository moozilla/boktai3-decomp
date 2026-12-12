#ifndef GUARD_HRESVELGR_EFFECT_ENTRY_H
#define GUARD_HRESVELGR_EFFECT_ENTRY_H

#include "global.h"
#include "scene/collision/contact_collider.h"

/* Entries and manager of the effect pool behind gEffectPoolManager. Names are tentative. */
struct HresvelgrEffectEntry {
    u32 flags;
    u8 unknown4[0xe8];
    u8 shadow[0x6e];
    u8 motionCount;
    u8 unknown15B[3];
    u16 delay; /* 0x15E: nonzero while the entry is in flight. */
    u8 unknown160[8];
    void *motions[4];
};

struct HresvelgrEffectManager {
    u8 unknown0[0x3c];
    u32 activeCount;
    u8 unknown40[8];
    struct HresvelgrEffectEntry entries[3];
};

static inline bool32 HresvelgrEffect_IsActive(const struct HresvelgrEffectEntry *entry)
{
    return entry->delay != 0;
}

void Hresvelgr_OnHomingShotCollision(struct ContactCollider *, struct ContactCollider *,
                                     struct HresvelgrEffectEntry *);
void EffectEntry_Release(struct HresvelgrEffectEntry *);

#endif
