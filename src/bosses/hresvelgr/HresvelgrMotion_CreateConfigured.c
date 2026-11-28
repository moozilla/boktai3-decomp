#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

void *Hresvelgr_CreateEffectPool(void);
struct MotionEntry *HresvelgrMotion_Create(struct ContactPosition *, u32, u32, u32);

struct MotionEntry *HresvelgrMotion_CreateConfigured(struct ContactPosition *origin, u32 type,
                                                     u32 height, u32 radius, u32 angularStep,
                                                     u32 lifetime)
{
    struct MotionEntry *entry;

    if (!gMotionEntryManager)
        gMotionEntryManager = Hresvelgr_CreateEffectPool();
    entry = HresvelgrMotion_Create(origin, type, 0, lifetime);
    if (!entry)
        return NULL;
    entry->radius = radius;
    entry->height = height;
    entry->angularStep = angularStep;
    return entry;
}
