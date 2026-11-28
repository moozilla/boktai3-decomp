#include "global.h"
#include "scene/areas/area_effect_link.h"
u32 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *p)
{
    if (p->stateEntered) {
        p->stateEntered = 0;
        return 1;
    }
    return 0;
}
