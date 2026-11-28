#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_RequestHandshakeFinish(void)
{
    if (gLinkSession)
        gLinkSession->unknown2B = 1;
}
