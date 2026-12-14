#include "global.h"
#include "player/player_slot_status.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void SceneActors_RunStateCallback(u32);

void Hresvelgr_RunStateCallback(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *saved = actor;
    actor->base.actionFinished = 0;
    if (!PlayerSlot_ReadStatus(0, 4)) {
        u32 one = 1;
        if (actor->base.stepFlags & one) {
            actor->base.actionFlags = 0;
            actor->base.actionFinished = 1;
        } else {
            SceneActors_RunStateCallback((u32)saved);
        }
    }
}
