#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_NotifyMenuClosed(void)
{
    if (gLinkSession)
        gLinkSession->menuClosed = 1;
}
