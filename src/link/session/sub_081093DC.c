#include "global.h"
#include "scene/areas/area_effect_link.h"
bool32 sub_081093DC(void)
{
    if (!gLinkSession || !gLinkSession->menuClosed)
        return FALSE;
    return TRUE;
}
