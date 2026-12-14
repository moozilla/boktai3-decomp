#include "scene/actor/scene_actor_control_begin.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
void SceneActorControl_OnIdle(void);
// confidence=low: starts the actor callback at 0x234 then consumes its trigger.
static inline void SetFlags(struct ChaseActor *actor, u32 mask)
{
    u32 value = mask;
    value |= actor->base.reactionFlags;
    actor->base.reactionFlags = value;
}
void SceneActorControl_UpdateCallbackTrigger(struct ChaseActor *actor)
{
    u32 taken = SceneActorControl_TakeFlag(&actor->base.stateEntered);
    if (taken) {
        SceneActorChase_SetControl(actor, actor->base.onDefeat, 0x11);
    } else if (actor->base.stepDone) {
        Trigger_ConsumePending(((u8 *)actor) + 0xC, 1);
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SetFlags(actor, 0x1000);
    } else {
        actor->base.stateTimer++;
    }
}
