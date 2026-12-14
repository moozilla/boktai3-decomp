#include "global.h"
#include "engine/input.h"
#include "gba/io_reg.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
// debug state: pressing R requests the next Hresvelgr animation (skipping 0) and counts the action timer

void HresvelgrDebug_CycleAnimation(struct HresvelgrTravelActor *actor)
{
    if (gPadState[0].pressed & R_BUTTON) {
        s32 animation = (actor->base.actionState + 1) % HRESVELGR_ANIMATION_COUNT;
        if (!animation)
            animation = 1;
        actor->base.actionAnimation = animation;
    }
    actor->base.actionTimer++;
}
