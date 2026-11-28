#include "scene/areas/area_effect_link.h"
s32 Div(s32, s32);
static inline u16 AreaEffect_GetLinkResourceValue(struct AreaEffectLinkState *link)
{
    if (!link)
        return 0;
    return link->value;
}
s32 AreaEffect_ScaleLinkResourceGain(s32 gain)
{
    u32 value = AreaEffect_GetLinkResourceValue(gLinkSession);
    return Div(value * gain, 140);
}
