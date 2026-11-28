#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_SetCancelRequest(u32 v)
{
    if (gLinkSession)
        gLinkSession->readyPhase = v;
}
