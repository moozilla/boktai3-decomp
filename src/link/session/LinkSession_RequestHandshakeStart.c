#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_RequestHandshakeStart(void)
{
    if (gLinkSession)
        gLinkSession->acknowledgeActive = 1;
}
