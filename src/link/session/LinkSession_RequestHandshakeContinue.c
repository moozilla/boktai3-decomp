#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_RequestHandshakeContinue(void)
{
    if (gLinkSession)
        gLinkSession->confirmReady = 1;
}
