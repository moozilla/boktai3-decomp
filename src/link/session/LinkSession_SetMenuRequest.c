#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_SetMenuRequest(u32 v)
{
    if (gLinkSession)
        gLinkSession->menuEvent = v;
}
