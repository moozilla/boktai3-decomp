#include "global.h"
#include "engine/input.h"
#include "gba/io_reg.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void sub_0819D190(struct HresvelgrTravelActor *actor)
{
    if (gPadState[1] & R_BUTTON) {
        s32 animation = (actor->currentAnimation + 1) % HRESVELGR_ANIMATION_COUNT;
        if (!animation)
            animation = 1;
        actor->requestedAnimation = animation;
    }
    actor->actionTimer++;
}
