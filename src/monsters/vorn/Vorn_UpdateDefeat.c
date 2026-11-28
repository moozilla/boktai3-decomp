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
void SceneActorEffects_AdvanceSteps(void *, u32);
void SceneActor_CallContextScriptB(struct RoomActor *actor);
void Vorn_SendMessage(struct ChaseActor *actor);
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *actor);

union HitSparkTable {
    const u16 *table;
    struct {
        u16 offset;
        u8 page;
        u8 region;
    } encoded;
};

static inline const u16 *ReadSparkTable(const union HitSparkTable *r)
{
    return r->table;
}

static inline void Vorn_ClearRoute(struct ChaseActor *actor,
                                   struct SceneActorRegistryControl *control, u32 cleared)
{
    SceneActorChase_ClearActorFlags(actor, 0x141C0);
    control->counter = cleared;
    control->field14 = cleared;
    control->timer = cleared;
}

static inline void Vorn_InstallIdleControl(struct ChaseActor *actor, void *callback, u32 kind,
                                           u32 prepared)
{
    actor->base.field2B2 = prepared;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = callback;
    SceneActorChase_ResetMotionControl(actor);
}
static inline void Vorn_PrepareDefeatStateEntry(struct ChaseActor *actor, u32 prepared)
{
    actor->base.counter2AC = 0;
    actor->base.field2B1 = prepared;
}
/* Completes the defeat sequence, dispatches its script, and enters idle control. */
void Vorn_UpdateDefeat(struct ChaseActor *actor)
{
    s32 values[8];
    union SceneActorRegistryPackedPosition range;
    struct ScriptUtilityArguments arguments;
    u16 script;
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
        Vorn_ClearRoute(actor, &actor->group.common.control, 0);
        {
            struct ContactCollider *collider = &actor->base.colliderA;
            collider->flags |= 4;
        }
        Vorn_SendMessage(actor);
    }
    SceneActorTerrain_ClearCollisionTimers((void *)actor);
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
            union HitSparkTable source = {0};
            const u16 *table;
            source.encoded.offset = (u16)RANDOM_TABLE_ADDR;
            source.encoded.page = (u8)(RANDOM_TABLE_ADDR >> 16);
            source.encoded.region = (u8)(RANDOM_TABLE_ADDR >> 24);
            table = ReadSparkTable(&source);
            SceneActorEffects_SpawnDefeatSparks(actor, &range.position, table,
                                                SceneActorEffects_NextSparkCount(table));
        }
        category = actor->base.category;
        if (category == 4 || category == 1 || category == 5 || category == 7 || category == 6 ||
            category == 0x18 || category == 0x19)
            Sound_PlaySong(0xE5);
    }
    script = actor->base.script1F8;
    if (script) {
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.parameters1FC[0];
        values[4] = actor->base.parameters1FC[1];
        values[5] = actor->base.parameters1FC[2];
        values[6] = actor->base.hitOwners;
        values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
    if (!SceneActorChase_QueryMotionFlagComponent(actor, 0x4000) &&
        (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    actor->base.attachmentTimer = 0;
    ActorStatus_SetDrawableFlags(actor, 1);
    Vorn_InstallIdleControl(actor, SceneActorControl_OnIdle, 16, 1);
    SceneActorChase_SelectState(actor, 1, 0, 2);
    Vorn_PrepareDefeatStateEntry(actor, 1);
    ActorShadow_Disable(actor->base.shadow);
}
