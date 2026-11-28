#include "global.h"
#include "scene/areas/area_effect_link.h"
u8 LinkSession_HasParticipantCount(struct AreaEffectLinkState *, u32);
s32 LinkSession_CheckSessionReady(struct AreaEffectLinkState *p)
{
    s32 slot = p->playerSlot;
    if (slot < 0 || slot != p->localPlayer || p->lostFrames > 0xE ||
        !LinkSession_HasParticipantCount(p, p->participantCount))
        return -1;
    return 0;
}
