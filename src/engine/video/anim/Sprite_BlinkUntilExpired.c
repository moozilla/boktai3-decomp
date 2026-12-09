#include "global.h"
static const s16 sDisplayBlinkPeriods[] = {8, 4, 2, 0};
s32 Mod(s32, s32);
s32 Sprite_BlinkUntilExpired(u32 *flags, s32 age, s32 slowLimit, s32 fastLimit)
{
    s32 index = 2;
    if (age <= fastLimit) {
        index = 0;
        if (age > slowLimit)
            index = 1;
    }
    if (Mod(age, sDisplayBlinkPeriods[index]) == 0) {
        if (*flags & 1)
            *flags &= ~1;
        else
            *flags |= 1;
    }
    if (age <= 60)
        index = 0;
    else {
        *flags |= 1;
        index = 1;
    }
    return index;
}
