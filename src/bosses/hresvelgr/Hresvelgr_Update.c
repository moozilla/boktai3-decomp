#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_UpdateAnimationAndTargets(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateBehaviorMode(struct HresvelgrTravelActor *);
u32 Hresvelgr_ApplyRequestedAction(struct HresvelgrTravelActor *);
void Hresvelgr_RunStateCallback(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateCollisionPresentation(struct HresvelgrTravelActor *);
void Hresvelgr_CopyUpdateTable(struct HresvelgrTravelActor *);
/* The task's per-frame callback. While the engine is paused, the facing action (move 13) is
 * marked finished. */
u32 Hresvelgr_Update(struct HresvelgrTravelActor *actor)
{
    if (gEnginePauseFlags) {
        gPlayerBackgroundState = 0;
        if (actor->base.actionState == HRESVELGR_MOVE_FACING_ACTION)
            actor->base.actionFinished = 1;
    } else {
        Hresvelgr_UpdateAnimationAndTargets(actor);
        Hresvelgr_UpdateBehaviorMode(actor);
        Hresvelgr_ApplyRequestedAction(actor);
        Hresvelgr_RunStateCallback(actor);
        Hresvelgr_UpdateCollisionPresentation(actor);
        Hresvelgr_CopyUpdateTable(actor);
        actor->base.effectTimer++;
    }
    return 0;
}
