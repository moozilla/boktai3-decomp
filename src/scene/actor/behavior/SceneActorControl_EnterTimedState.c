#include "scene/motion/scene_actor_chase_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_reaction.h"
#include "debug.h"

void SceneActorControl_EnterTimedState(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (!SceneActorChase_MotionFlags(actor, 0x20))
        SceneActorChase_SetBehavior(actor, 10);
    actor->base.stateTimer++;
}
