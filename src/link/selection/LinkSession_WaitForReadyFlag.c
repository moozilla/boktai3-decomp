#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void SceneMenu_WaitForConfirmation(void);

u32 LinkSession_WaitForReadyFlag(struct AreaEffectLinkState *p)
{
    LinkSession_ConsumeStateEntry(p);
    if (p->confirmReady != 0)
        LinkSession_SetState(p, 0x1a, SceneMenu_WaitForConfirmation);
}
