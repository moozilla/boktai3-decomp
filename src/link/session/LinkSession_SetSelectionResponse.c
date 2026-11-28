#include "global.h"
#include "scene/areas/area_effect_link.h"
void Sound_FadeOutChannel10(s32);

static inline u8 LinkSession_IsIdle(struct AreaEffectLinkState *p)
{
    if (p->unknown1C == 0)
        return TRUE;
    return FALSE;
}
void LinkSession_SetSelectionResponse(u32 response)
{
    if (gLinkSession) {
        struct AreaEffectLinkState *p = gLinkSession;
        if (!LinkSession_IsIdle(p)) {
            p->menuChoice = response;
            Sound_FadeOutChannel10(1);
        }
    }
}
