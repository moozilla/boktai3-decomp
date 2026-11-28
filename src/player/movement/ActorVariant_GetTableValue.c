#include "global.h"
extern const u16 gUnk_08610980[], gUnk_086109F4[], gUnk_08610A68[], gUnk_08610ADC[];
s32 ActorVariant_GetTableValue(s32 kind, s32 index)
{
    s32 result;
    if (kind == 0)
        result = gUnk_08610980[index];
    else if (kind == 1)
        result = gUnk_086109F4[index];
    else if (kind == 2)
        result = gUnk_08610A68[index];
    else if (kind == 6)
        result = gUnk_08610ADC[index];
    else
        return 0;
    return result;
}
