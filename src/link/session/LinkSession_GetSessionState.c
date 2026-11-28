#include "global.h"
#include "scene/areas/area_effect_link.h"
s32 LinkSession_GetSessionState(void)
{
    if (gLinkSession)
        return gLinkSession->unknown1C;
    return 0;
}
