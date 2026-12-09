#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gHresvelgrReactionHandlers[])(void *);

u32 Hresvelgr_ApplyRequestedAction(struct HresvelgrTravelActor *actor)
{
    if (actor->requestedAnimation < 1 || actor->requestedAnimation > 39)
        return 0;
    Hresvelgr_StartReaction(actor, gHresvelgrReactionHandlers[actor->requestedAnimation],
                            actor->requestedAnimation);
    return 1;
}
