#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
// clears field2B1 and increments counter2AC unless the contact query callback handles the frame (unreferenced)
s32 Callback_InvokeActor(void *, void *);

// confidence=low: scene actor state tick: clears the entry flag, runs the update callback and counts frames while it reports idle.
void SceneActorTarget_UpdateIdleCounter(struct ChaseActor *actor)
{
    if (actor->base.field2B1)
        actor->base.field2B1 = 0;
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        actor->base.counter2AC++;
}
