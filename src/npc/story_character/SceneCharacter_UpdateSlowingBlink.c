#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"
/* Blink for 15 frames: bit 0 of the phase sets display flag 0x100, and each
 * phase lasts one frame longer than the last. */
void SceneCharacter_UpdateSlowingBlink(void *context, struct SceneActor *actor)
{
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        actor->ticks = 1;
        actor->animationPhase = 1;
    }
    if (actor->ticks > 15) {
        actor->finished = 1;
        return;
    }
    if (actor->animationPhase & 1)
        SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_HIDDEN);
    if (actor->ticks) {
        u32 remaining = actor->ticks - 1;
        actor->ticks = remaining;
        if (remaining == 0) {
            actor->animationPhase += 1;
            actor->ticks = actor->animationPhase;
        }
    }
}
