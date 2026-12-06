#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_control_begin.h"
// state update: begins standing control on entry then counts to 60 and enters state 0/0/2 unless the contact query handles it (unreferenced)
s32 Callback_InvokeActor(void *, void *);

// confidence=low: scene actor wait state: on entry retargets the saved target; after 60 idle frames switches to behaviour 2.
void SceneActorTarget_UpdateStandingWait(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorControl_Begin(actor, actor->base.onStanding, 0, 0);
    }
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
        if ((s32)actor->base.counter2AC > 59)
            SceneActorTerrain_EnterState(actor, 0, 0, 2);
        else
            actor->base.counter2AC++;
    }
}
