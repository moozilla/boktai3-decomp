#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_ClearParticipantCounters(struct AreaEffectLinkState *p)
{
    s32 i;
    p->sendByteIndex = 0;
    for (i = 0; i < 4; i++)
        p->receivedByteCounts[i] = 0;
}
