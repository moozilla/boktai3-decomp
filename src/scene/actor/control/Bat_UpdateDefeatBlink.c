#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reaction.h"
#include "script/script_utility.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
void *Bestiary_GetEntryForActor(u32, u32);
void Bestiary_UnlockEntry(void *);
void SceneActorBehavior_CallDropScript(struct RoomActor *);
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *);
u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);
void Bat_UpdateDefeatBlink(struct ChaseActor *actor, s32 frame)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 10);
        SceneActorPlacement_PlayCategoryEventSound((void *)actor);
        {
            struct ContactCollider *collider = &actor->base.colliderA;
            collider->flags |= CONTACT_COLLIDER_DISABLED;
        }
    }
    if (!Sprite_BlinkUntilExpired(actor->base.drawable, frame, 10, 30))
        return;
    actor->base.stepDone = 1;
    script = (u16)actor->base.defeatScript;
    if (script) {
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.scriptArguments[0];
        values[4] = actor->base.scriptArguments[1];
        values[5] = actor->base.scriptArguments[2];
        values[6] = actor->base.hitOwners;
        values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
    if (!(ActorStatus_MotionFlags(actor, 0x4000)) && (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    if (!(ActorStatus_BehaviorFlags(actor, 0x400)))
        SceneActorBehavior_CallDropScript((void *)actor);
    actor->base.attachmentTimer = 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    ActorShadow_Disable(actor->base.shadow);
}
