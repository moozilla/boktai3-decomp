#include "global.h"
#include "monsters/centipede/centipede_body.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"

s32 Centipede_RemoveLastSegment(struct ChaseActor *);

void CentipedeBody_ConvergeReactionMotion(struct ChaseActor *actor)
{
    struct TentacleBody *trail = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        s32 segments;
        SceneActorChase_SetMotionFlags(actor, 0x20);
        ActorStatus_ClearMotionFlags(actor, 1);
        segments = Div(actor->base.health, trail->healthPerSegment);
        for (; segments < trail->remainingSegments; segments++)
            Centipede_RemoveLastSegment(actor);
    }
    SceneActorStagger_EnableMovementEffects(actor);
    if (SceneActorDisplacement_Step(&actor->base)) {
        actor->base.stepDone = 1;
        ActorStatus_ClearMotionFlags(actor, 0x20);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetState(actor, 0, 0, 5);
        actor->base.body.direction = actor->base.tracking.heading;
        actor->base.animationDurationScale = 64;
    }
}
