#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reaction.h"
void Bat_UpdateRoostAnimation(struct ChaseActor *);
void Bat_UpdateRoost(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, (void *)Bat_UpdateRoostAnimation, 34);
        ActorShadow_Disable(actor->base.shadow);
    }
    if (!((u8(*)(struct ChaseActor *))actor->base.contactQuery.opaque)(actor))
        ++actor->base.stateTimer;
}
