#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gUnk_08611E1C[])(void *);

u32 Hresvelgr_ApplyRequestedAction(struct HresvelgrTravelActor *actor)
{
    if (actor->requestedAnimation < 1 || actor->requestedAnimation > 39)
        return 0;
    Hresvelgr_StartReaction(actor, gUnk_08611E1C[actor->requestedAnimation],
                            actor->requestedAnimation);
    return 1;
}
