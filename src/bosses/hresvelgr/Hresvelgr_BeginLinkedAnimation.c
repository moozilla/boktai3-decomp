#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "player/cutscene/player_script.h"

void Hresvelgr_BeginDefeatAnimation(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_ConsumeActionEntry(actor)) {
        if (actor->base.actionState != 38)
            Hresvelgr_SetActionAnimation(actor, HRESVELGR_MOVE_DEFEAT);
        Player_AddExperience(self->experienceReward);
    }
    actor->base.actionTimer++;
}
