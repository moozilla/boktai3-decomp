#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void LinkSession_EnterCompletedState(void);
u32 LinkSession_WaitForCompletionFlag(struct AreaEffectLinkState *p)
{
    LinkSession_ConsumeStateEntry(p);
    if (p->unknown2B)
        LinkSession_SetState(p, 0x1C, LinkSession_EnterCompletedState);
}
