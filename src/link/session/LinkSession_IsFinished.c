#include "global.h"
#include "scene/areas/area_effect_link.h"
// True when the link session task exists and its finished flag is set
bool32 LinkSession_IsFinished(void)
{
    if (!gLinkSession || !gLinkSession->finished)
        return FALSE;
    return TRUE;
}
