#include "global.h"
#include "link/wireless/scene_pool.h"
#include "engine/ram.h"

s32 Mod(s32, s32);

void ScenePool_SetLateralControlSchedule(struct ScenePoolEntry *entry, s32 setting, s32 low,
                                         s32 high)
{
    s32 range;
    s32 delay;
    entry->settingB = setting;
    range = high - low;
    delay = low;
    if (range != 0) {
        gRandomIndex = (gRandomIndex + 1) & 0x3ff;
        delay += Mod(*(const u16 *)((gRandomIndex << 1) + (u32)gRandomTable), range);
    }
    entry->delayB = delay;
}
