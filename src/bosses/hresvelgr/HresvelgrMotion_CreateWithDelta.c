#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

void *Hresvelgr_CreateEffectPool(void);
struct MotionEntry *HresvelgrMotion_Create(struct ContactPosition *, u32, u32, u32);

struct MotionEntry *HresvelgrMotion_CreateWithDelta(struct ContactPosition *origin,
                                                    struct ContactPosition *delta, u32 type,
                                                    u32 lifetime)
{
    struct MotionEntry *entry;

    if (!gMotionEntryManager)
        gMotionEntryManager = Hresvelgr_CreateEffectPool();
    entry = HresvelgrMotion_Create(origin, type, 1, lifetime);
    if (!entry)
        return NULL;
    entry->delta = *delta;
    return entry;
}
