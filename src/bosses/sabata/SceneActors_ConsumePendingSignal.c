#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"

s32 SceneActors_ConsumePendingSignal(struct SabataActorState *p)
{
    s32 r;
    if (p->frontalImpact == 0) {
        r = 0;
    } else {
        p->frontalImpact = 0;
        r = 1;
    }
    return r;
}
