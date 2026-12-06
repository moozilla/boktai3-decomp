#include "global.h"
#include "scene/areas/area_effect_link.h"
// Sets byte 0x25 of the link session state to 1; no reader identified yet
void LinkSession_SetFlag25(void)
{
    if (gLinkSession)
        gLinkSession->unknown25[0] = 1;
}
