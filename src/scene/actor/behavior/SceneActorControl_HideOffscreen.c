#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
// confidence=low: hides the drawable and moves the actor above the active field.
static inline void SetFlags(struct ChaseActor *actor, u32 mask)
{
    u16 value = mask;
    value |= actor->base.motionFlags;
    actor->base.motionFlags = value;
}
void SceneActorControl_HideOffscreen(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        struct ContactPosition *position;
        if (actor->base.drawableKind == 0)
            position = &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)
                            ->sprite.position;
        else
            position =
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.position;
        position->y = 30000;
    }
    actor->base.body.position.x = 0;
    actor->base.body.position.y = 30000;
    actor->base.body.position.z = 0;
    ActorStatus_SetDrawableFlags(actor, 1);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorTerrain_DisableCollision(actor);
    SetFlags(actor, 0x40);
    actor->base.stateTimer++;
}
