#include "scene/actor/scene_actor_defeat_effects.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "effects/particles/spark_particle.h"
#include "ui/books/bestiary.h"
#include "engine/math/monster_particle_random.h"
#include "scene/actor/scene_actor_part_burst.h"

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void SceneActorEffects_AdvanceSteps(void *, s32);
void SceneActor_CallContextScriptB(struct RoomActor *actor);
void Vorn_SendMessage(struct ChaseActor *actor);
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *actor);

/* Completes the defeat sequence, dispatches its script, and enters idle control. */
void Vorn_UpdateDefeat(struct ChaseActor *actor)
{
    union SceneActorRegistryPackedPosition range;

    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 10);
        actor->base.restart = 0;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        if (SceneActorChase_QueryMotionFlagComponent(actor, 8))
            Sound_PlaySong(0x12A);
        SceneActorReaction_ResetRouteControl(actor, &actor->group.common.control);
        {
            struct ContactCollider *body = &actor->base.colliderA;
            body->flags |= CONTACT_COLLIDER_DISABLED;
        }
        Vorn_SendMessage(actor);
    }
    SceneActorTerrain_ClearCollisionTimers(&actor->base);
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    if (!SceneActorTurn_ActorFlags(actor, 0x400)) {
        u8 category;
        SceneActor_CallContextScriptB(&actor->base);
        range.packed.x = 80;
        range.packed.y = 60;
        range.packed.z = 60;
        {
            const u16 *table = EWRAM_TABLES->randomTable;
            SceneActorEffects_SpawnDefeatSparks(actor, &range.position, table,
                                                SceneActorEffects_NextSparkCount(table));
        }
        category = actor->base.category;
        if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
            category == MONSTER_CATEGORY_SKELETON || category == MONSTER_CATEGORY_SKELETON_ARMED ||
            category == MONSTER_CATEGORY_SKELETON_GUARD || category == MONSTER_CATEGORY_IVY ||
            category == MONSTER_CATEGORY_VORN)
            Sound_PlaySong(0xE5);
    }
    SceneActor_RunDefeatScript(actor);
    if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
        (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    actor->base.attachmentTimer = 0;
    ActorStatus_SetDrawableFlags(actor, 1);
    SceneActorChase_SetTypedControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SelectState(actor, 1, 0, 2);
    SceneActorChase_ResetStateEntry(actor);
    ActorShadow_Disable(actor->base.shadow);
}
