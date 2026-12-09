#include "global.h"

extern const u32 gModifierMenuSourceCounts[];

s32 ModifierMenu_ClampSourceId(u32 category, s32 id)
{
    s32 count = gModifierMenuSourceCounts[category];
    if (id < 0)
        id = 0;
    else if (id >= count)
        id = count - 1;
    return id;
}
