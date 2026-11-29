#include "global.h"
#include "scene/areas/area_effect_link.h"
u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void Hud_SetMode(s32);

u32 LinkSession_EnterCompletedState(struct AreaEffectLinkState *p)
{
    if (LinkSession_ConsumeStateEntry(p)) {
        Hud_SetMode(7);
        p->finished = 1;
    }
}
