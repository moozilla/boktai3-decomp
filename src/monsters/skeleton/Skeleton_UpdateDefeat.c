#include "engine/word_flags.h"
#include "scene/actor/scene_actor_action.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/motion/contact_position_motion.h"
#include "engine/math/random.h"
#include "scene/actor/scene_actor_defeats.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_behavior.h"
#include "monsters/skeleton/skeleton.h"
#include "scene/actor/scene_actor_reaction.h"
#include "script/script_utility.h"
#include "engine/engine.h"
#include "engine/runtime.h"
#include "effects/particles/spark_particle_spawn.h"

void SceneActorEffects_AdvanceSteps(void *, s32);
s32 Bestiary_GetEntryForActor(u32, s32);
void Bestiary_UnlockEntry(u32);
void SceneActorBehavior_CallTerrainScript(struct RoomActor *actor);
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *actor);
struct Projectile;
struct Projectile *SpriteProjectile_Create(struct ContactPosition *position,
                                           struct ContactPosition *velocity, u32 resource,
                                           u32 script, u32 sequence, u32 lifetime, u32 flags,
                                           u32 colliderFlags, s32 palette, u32 flip, u32 speed,
                                           s32 colliderKind, s32 sizeX, s32 sizeY, s32 sizeZ);
void Player_AddExperience(s32);
void Player_RefreshLifeState(u32, u32);
void Skeleton_InitializeCategoryProfile(struct ChaseActor *actor);
void Skeleton_InitVariantMotion(void *);

static inline void Skeleton_RunDefeatScript(struct ChaseActor *actor)
{
    u16 script = (u16)actor->base.script1F8;
    if (script) {
        s32 values[8];
        struct ScriptUtilityArguments arguments;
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
}

static inline u8 Skeleton_RollSparkCount(void)
{
    u16 sample = Random_NextSample();
    u8 extra = sample & 3;
    return extra + 1;
}

static inline void Skeleton_SpawnDefeatSpark(const struct RoomActor *actor,
                                             const struct ContactPosition *spread, s32 angle)
{
    SparkParticle_Spawn(&actor->body.position, Skeleton_RollSparkCount(), spread, angle, 4, 20, 2,
                        1);
}

static inline void Skeleton_SpawnDefeatSparks(struct ChaseActor *actor)
{
    struct ContactPosition range;
    u8 category;
    range.x = 80;
    range.y = 60;
    range.z = 60;
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0x20);
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0x40);
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0x5E);
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0x80);
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0xC4);
    Skeleton_SpawnDefeatSpark(&actor->base, &range, 0xF0);
    category = MonsterInit_GetCategory(actor);
    if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
        category == MONSTER_CATEGORY_SKELETON || category == MONSTER_CATEGORY_SKELETON_ARMED ||
        category == MONSTER_CATEGORY_SKELETON_GUARD || category == MONSTER_CATEGORY_IVY ||
        category == MONSTER_CATEGORY_VORN)
        Sound_PlaySong(0xE5);
}

static inline void Skeleton_DropEquipment(struct ChaseActor *actor, enum MonsterCategory category)
{
    struct ContactPosition velocity;
    struct ContactPosition position;
    u32 angle = (actor->base.body.direction + 0x80) & 0xFF;
    ContactPosition_SetPolarOffset(&velocity, angle, 10);
    position = actor->base.body.position;
    position.y += 200;
    velocity.y = 54;
    SpriteProjectile_Create(&position, &velocity, 0xD45E, 0x1DC3,
                            category == MONSTER_CATEGORY_SKELETON_ARMED ? 4 : 0, 0x1A, 2, 0, 0x13C,
                            0, 0, 0, 0, 0, 0);
}

static inline void Skeleton_AwardDefeat(struct ChaseActor *actor, struct Skeleton *context,
                                        u16 *motionFlags)
{
    u32 noReward;
    Skeleton_RunDefeatScript(actor);
    noReward = 0x4000;
    if (!(*motionFlags & noReward) && (u32)(MonsterInit_GetCategory(actor) - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(MonsterInit_GetCategory(actor), actor->base.paletteOffset));
    Player_AddExperience(context->defeatExperience);
    Player_RefreshLifeState(actor->base.hitAttributes, actor->base.fieldA1);
}

/* Motion flag 0x4000 skips rewards. A downed skeleton waits out its revival
 * timer with one health point. A killing hit or a timeout blocker skips the
 * wait and records the defeat immediately. */
void Skeleton_UpdateDefeat(struct ChaseActor *actor)
{
    struct Skeleton *context = actor->base.context;
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    u32 noRewardMask, skipReward;
    u16 *motionFlags;
    u32 *actions;

    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SKELETON_PROFILE_FINAL_DEFEAT);
        actor->base.restart = 0;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        SceneActorReaction_ResetRouteControl(actor, &group->control);
        actor->base.colliderA.flags |= CONTACT_COLLIDER_DISABLED;
        if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_SKELETON_GUARD)
            Skeleton_DropEquipment(actor, MONSTER_CATEGORY_SKELETON_GUARD);
        else if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_SKELETON_ARMED)
            Skeleton_DropEquipment(actor, MONSTER_CATEGORY_SKELETON_ARMED);
        {
            u32 placement = 0x1800;
            actor->base.placementFlags |= placement;
        }
    }

    SceneActorTerrain_ClearCollisionTimers(&actor->base);
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    actor->base.attachmentTimer = 0;
    actor->base.colliderA.responseValue = 0;
    noRewardMask = 0x4000;
    skipReward = actor->base.motionFlags & noRewardMask;
    motionFlags = &actor->base.motionFlags;
    if (skipReward) {
        Skeleton_RunDefeatScript(actor);
        if (!(*motionFlags & noRewardMask) && (u32)(MonsterInit_GetCategory(actor) - 11) > 2)
            Bestiary_UnlockEntry(Bestiary_GetEntryForActor(MonsterInit_GetCategory(actor),
                                                           actor->base.paletteOffset));
        Skeleton_SpawnDefeatSparks(actor);

        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetState(actor, 3, 0, 0);
        {
            u32 reaction = 0x1000;
            actor->base.reactionFlags |= reaction;
        }
        ActorShadow_Disable(actor->base.shadow);
        Trigger_ConsumePending(actor->base.receiver, 1);
        return;
    }

    if (actor->base.hitReactionFlags & 0x7F) {
        u32 hit = actor->base.hitAttributes & 0x100017;
        actions = &context->actionFlags;
        if (hit)
            goto defeated;
    }
    if (!Skeleton_TestActionFlags(context, SKELETON_ACTION_SKIP_TIMEOUT_MASK, &actions)) {
        SceneActorChase_SetControl(actor, SceneActorReaction_TickHiddenTimeout, 0x39);
        SceneActorChase_SetState(actor, 3, 0, 0);
        actor->base.health = 1;
        {
            u32 disable = 0x40;
            u32 armed = SKELETON_ACTION_RESTORE_ARMED;
            *motionFlags &= ~disable;
            if (SceneActorChase_Test(*actions, armed)) {
                MonsterInit_SetCategory(actor, MONSTER_CATEGORY_SKELETON_ARMED);
                Skeleton_InitializeCategoryProfile(actor);
                Skeleton_InitVariantMotion(actor);
            }
        }
        /* A delay past the limit disables revival even in the hidden state. */
        if (context->revivalDelay > 19999) {
            Skeleton_AwardDefeat(actor, context, motionFlags);
        } else {
            Player_AddExperience(context->downedExperience);
        }
        {
            u32 down = SKELETON_ACTION_DOWN;
            *actions |= down;
        }
        Sound_PlaySong(0x3AD);
    } else {
    defeated:
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetState(actor, 1, 0, 2);
        if (WordFlags_Has(SKELETON_ACTION_RESTORE_ARMED, actions))
            MonsterInit_SetCategory(actor, MONSTER_CATEGORY_SKELETON_ARMED);
        SceneActorBehavior_CallTerrainScript(&actor->base);
        Skeleton_AwardDefeat(actor, context, motionFlags);
        SceneActor_RecordDefeatCounts(&actor->base);
        Skeleton_SpawnDefeatSparks(actor);
        SceneActorRecord_RecordDefeat(actor);
    }
    ActorShadow_Disable(actor->base.shadow);
}
