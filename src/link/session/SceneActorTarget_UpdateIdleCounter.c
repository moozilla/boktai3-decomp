#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
// clears stateEntered and increments stateTimer unless the contact query callback handles
// the frame (unreferenced)
s32 Callback_InvokeActor(void *, void *);

// confidence=low: scene actor state tick: clears the entry flag, runs the update callback and counts frames while it reports idle.
void SceneActorTarget_UpdateIdleCounter(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        actor->base.stateTimer++;
}
