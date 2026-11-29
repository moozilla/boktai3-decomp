#include "bosses/vanargand/paired_scene_actor.h"
#include "global.h"

// confidence=low: re-enters the current state (1..0x1D) through the same request path as
// Vanargand_ResetState (sub_081AF76C), or clears it; called on paired scene halves by sub_081B5D8C.

static inline void EnterState(struct PairedSceneHalf *actor, u8 state)
{
    u32 mask = 0x100;
    u32 blocked = actor->actionFlags & mask;
    if (blocked)
        return;
    if (actor->requestedState >= 0x19 && actor->requestedState <= 0x1a) {
        if (!actor->finished)
            return;
    }
    actor->requestedState = state;
    actor->state = state;
    actor->entered = 1;
    actor->finished = blocked;
    actor->stateTimer = blocked;
    actor->actionCounters[0] = blocked;
    actor->actionCounters[1] = blocked;
}
void sub_081AFF98(struct PairedSceneHalf *actor)
{
    if ((u8)(actor->state - 1) > 0x1c)
        actor->state = 0;
    else
        EnterState(actor, actor->state);
}
