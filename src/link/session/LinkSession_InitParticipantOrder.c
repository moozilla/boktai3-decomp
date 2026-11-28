#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_InitParticipantOrder(struct AreaEffectLinkState *p)
{
    struct LinkSessionData *data = (struct LinkSessionData *)p->sessionData;
    s32 i;
    for (i = 0; i < p->participantCount; i++)
        data->playerKinds[i] = i;
    for (; i < 5; i++)
        data->playerKinds[i] = 4;
}
