#include "global.h"
#include "scene/areas/area_effect_link.h"
static inline u16 LinkSession_GetWord(struct AreaEffectLinkState *session, s32 player)
{
    if (player < 0)
        return 0xFFFF;
    return session->selection[player];
}
u32 LinkSession_HasParticipantCount(struct AreaEffectLinkState *session, s32 count)
{
    s32 present = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (LinkSession_GetWord(session, i) != 0xFFFF)
            present++;
    }
    if (present == count)
        return 1;
    return 0;
}
