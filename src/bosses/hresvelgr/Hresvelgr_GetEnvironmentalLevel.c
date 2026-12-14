#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"
s32 AreaEffect_IsPositionCovered(void *);
s32 Hresvelgr_GetEnvironmentalLevel(struct HresvelgrTravelActor *actor)
{
    s32 r;
    if (gPlayerEffectPendingCount) {
        r = 4;
    } else if (AreaEffect_IsPositionCovered(&actor->base.body.position) == 0) {
        r = 0;
    } else {
        r = gGameState->sunLevel;
    }
    return r;
}
