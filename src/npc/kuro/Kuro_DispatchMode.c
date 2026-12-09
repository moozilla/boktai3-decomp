#include "npc/story_character/state_actor.h"

extern void (*const gKuroModeHandlers[])(void *ctx, struct StateActor *actor);

void Kuro_DispatchMode(void *ctx, struct StateActor *actor)
{
    gKuroModeHandlers[actor->state](ctx, actor);
}
