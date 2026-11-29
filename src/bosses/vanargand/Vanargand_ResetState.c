#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_ResetState(struct PairedSceneHalf *actor, s32 state)
{
    u32 mask;
    u32 blocked;
    u8 *requested;
    u8 *ready;
    u8 current;
    if (state == 1 || state == 0x1b) {
        if (actor->health <= 0)
            actor->health = actor->maxHealth;
        mask = 0x100;
        blocked = actor->actionFlags & mask;
        if (blocked)
            return;
        requested = &actor->requestedState;
        current = *requested - 0x19;
        ready = &actor->finished;
        if (current <= 1) {
            if (!*ready)
                return;
        }
        *requested = state;
        actor->state = state;
        actor->entered = 1;
        *ready = blocked;
        actor->stateTimer = blocked;
        actor->actionCounters[0] = blocked;
        actor->actionCounters[1] = blocked;
    }
}
