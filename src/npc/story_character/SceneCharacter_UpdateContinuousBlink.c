#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"
/* Blink forever: toggle the phase every 16 frames; odd phases set display
 * flag 0x100. */
void SceneCharacter_UpdateContinuousBlink(void *context, struct SceneActor *actor)
{
    u32 t;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        actor->ticks = 0x10;
    }
    if (actor->animationPhase & 1)
        SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_HIDDEN);
    t = actor->ticks;
    if (t) {
        t--;
        actor->ticks = t;
        if (t == 0) {
            actor->animationPhase = (actor->animationPhase + 1) & 1;
            actor->ticks = 0x10;
        }
    }
}
