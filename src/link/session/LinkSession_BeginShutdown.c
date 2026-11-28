#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void StageIconDisplay_RequestKill(void);
void Serial_StopCommunication(void);
void LinkSession_BeginShutdown(struct AreaEffectLinkState *p, void (*callback)(void))
{
    p->participantCount = 0;
    p->shutdownState = p->unknown1C;
    LinkSession_SetState(p, 0, callback);
    StageIconDisplay_RequestKill();
    Serial_StopCommunication();
}
