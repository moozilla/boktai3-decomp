#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"

/* Ground slam passes a fifth argument (0x20) that this routine ignores. */
void HresvelgrEffectPool_CreateEntry(const struct ContactPosition *position, s32 heading, s32 speed,
                                     s32 interval, u32 unused)
{
    if (!gEffectPoolManager)
        gEffectPoolManager = HresvelgrEffectPool_Create(0, 0, 0);
    if (interval <= 0)
        interval = 1;
    HresvelgrEffectPool_AllocateEntry(position, heading, speed, interval);
}
