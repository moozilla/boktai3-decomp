#include "global.h"

static const u32 sModifierMenuSourceCounts[] = {0x6, 0x6, 0x6, 0x6, 0x18, 0xC};

s32 ModifierMenu_ClampSourceId(u32 category, s32 id)
{
    s32 count = sModifierMenuSourceCounts[category];
    if (id < 0)
        id = 0;
    else if (id >= count)
        id = count - 1;
    return id;
}
