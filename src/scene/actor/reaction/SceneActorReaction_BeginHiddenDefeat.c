#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "script/script_utility.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void SceneActorEffects_AdvanceSteps(void *, u32);
void *Bestiary_GetEntryForActor(u32, u32);
void Bestiary_UnlockEntry(void *);
static inline u8 IsPrimary(struct ChaseActor *actor)
{
    if (actor->base.object == (void *)1)
        return 1;
    return 0;
}
void SceneActorReaction_BeginHiddenDefeat(struct ChaseActor *actor)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    if (!SceneActorReaction_TakePrepared(actor)) {
        return;
    }
    if (IsPrimary(actor)) {
        SceneActorReaction_ResetRouteControl(actor, &actor->group.common.control);
        /* Frame127 releases attachments without consuming offset outputs. */
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
    }
    ActorStatus_SetDrawableFlags(actor, 1);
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
    if ((!HalfwordFlags_Test(0x4000, &actor->base.motionFlags)) &&
        (((u32)(actor->base.category - 11)) > 2)) {
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    }
    actor->base.attachmentTimer = 0;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_WITHDRAWN, 0, SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN);
    SceneActorRecord_RecordDefeat(actor);
    ActorShadow_Disable(actor->base.shadow);
    switch (actor->base.category) {
        case 4:
            Sound_PlaySong(212);
            break;
        case 1:
            Sound_PlaySong(253);
            break;
        case 3:
            SceneActorPlacement_PlayVariantEventSound((void *)actor, 1);
            break;
        case 25:
            Sound_PlaySong(459);
            break;
        case MONSTER_CATEGORY_MIMIC:
            Sound_PlaySong(318);
            break;
        case 21:
            Sound_PlaySong(318);
            break;
    }
}
