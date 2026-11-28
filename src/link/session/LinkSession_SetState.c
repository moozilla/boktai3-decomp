#include "global.h"
#include "scene/areas/area_effect_link.h"
void LinkSession_SetState(struct AreaEffectLinkState *p, u8 state, void (*callback)(void))
{
    p->unknown1C = state;
    p->stateCallback = callback;
    p->menuElapsed = 0;
    p->stateEntered = 1;
}
