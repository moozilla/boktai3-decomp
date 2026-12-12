#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);

void Hresvelgr_BeginRestAnimation(struct HresvelgrTravelActor *actor)
{
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetHeading(actor, actor->savedHeading);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 26, 2, 4);
    }
    Hresvelgr_ClearMotion(actor);
    Hresvelgr_SetFlags(actor, 12);
}
