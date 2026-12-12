#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "monsters/skeleton/skeleton.h"
#include "scene/actor/scene_actor_reaction.h"
#include "script/script_utility.h"
#include "engine/engine.h"
#include "engine/math/monster_particle_random.h"
#include "engine/runtime.h"
#include "effects/particles/spark_particle.h"
#include "monsters/skeleton/enemy_defeat_statistics.h"

/* Skeleton defeat state (tentative). On entry: releases attachments, clears the route and,
 * for categories 6/7, emits a bone burst through SpriteProjectile_Create. Then three outcomes:
 * flag 0x4000 (no reward) sparks and idles; while the context is not finished it switches to
 * SceneActorReaction_TickHiddenTimeout (revival is disabled for delays above 19999); otherwise the
 * full defeat: script, reward, kill counters per category (saturating at 9999, plus one
 * counter per collider reaction flag) and a six-spark burst.
 * The burst arguments live in function-scope variables and are rematerialized at each call. */
void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void SceneActorEffects_AdvanceSteps(void *, u32);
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
void Player_AddExperience(u32);
void Player_RefreshLifeState(u32, u32);
void Skeleton_InitializeCategoryProfile(struct ChaseActor *actor);
void Skeleton_InitVariantMotion(void *);
void SceneActorRecord_RecordPair(u32, u32);

static inline void Count(s16 *p)
{
    if (*p < 9999)
        *p = *p + 1;
    else
        *p = 9999;
}
static inline s32 Clamp(s32 v)
{
    if (v > 9999)
        v = 9999;
    else if (v < 0)
        v = 0;
    return v;
}
static inline s32 Scale(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}
static inline u32 Masked16(u16 *p, u32 maskInput)
{
    u32 mask = maskInput;
    return *p & mask;
}
static inline u8 TestBits(u32 *p, u32 maskInput)
{
    u32 mask = maskInput;
    if (*p & mask)
        return 1;
    return 0;
}
static inline u32 Skeleton_StatusFlags(struct ChaseActor *actor, u32 maskInput)
{
    u32 mask = maskInput;
    return actor->base.statusFlags & mask;
}
static inline u8 Skeleton_NextSparkCount(const u16 *table, u32 wrap, u32 bits)
{
    u16 sample;
    gRandomIndex = (gRandomIndex + 1) & wrap;
    sample = ParticleRandom_ReadCursor(table, &gRandomIndex);
    sample &= bits;
    return sample + 1;
}
static inline void Polar(struct ContactPosition *v, s32 angle, s32 radius)
{
    v->x = Scale(gSineTable[(angle + 64) & 255] * radius);
    v->y = 0;
    v->z = Scale(gSineTable[angle & 255] * radius);
}
#define BURST(kind)                                                                                \
    do {                                                                                           \
        struct ContactPosition vec;                                                                \
        struct ContactPosition pos;                                                                \
        u32 angle = (actor->base.body.direction + 0x80) & 0xFF;                                    \
        Polar(&vec, angle, 10);                                                                    \
        pos = actor->base.body.position;                                                           \
        pos.y += 200;                                                                              \
        vec.y = 54;                                                                                \
        SpriteProjectile_Create(&pos, &vec, 0xD45E, 0x1DC3, kind, 0x1A, 2, 0, 0x13C, 0, 0, 0, 0,   \
                                0, 0);                                                             \
    } while (0)
static inline void RecordReaction(u32 flags)
{
    if (flags & 0x80)
        ((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[0] =
            Clamp(((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[0] + 1);
    else if (flags & 0x100)
        ((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[1] =
            Clamp(((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[1] + 1);
    else if (flags & 0x200)
        ((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[2] =
            Clamp(((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[2] + 1);
    else if (flags & 0x400)
        ((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[3] =
            Clamp(((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[3] + 1);
    else if (flags & 0x800)
        ((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[4] =
            Clamp(((struct EnemyDefeatStatistics *)gGameState)->reactionCounts[4] + 1);
}
static inline void RecordKill(struct ContactCollider *collider, u8 *category)
{
    switch (*category) {
        case 4: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category4);
            RecordReaction(flags);
            break;
        }
        case 1: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category1);
            RecordReaction(flags);
            break;
        }
        case 2: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category2);
            RecordReaction(flags);
            break;
        }
        case 3: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category3);
            RecordReaction(flags);
            break;
        }
        case 14: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category14);
            RecordReaction(flags);
            break;
        }
        case 24: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category24);
            RecordReaction(flags);
            break;
        }
        case 10: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category10);
            RecordReaction(flags);
            break;
        }
        case 5:
        case 6:
        case 7: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category5To7);
            RecordReaction(flags);
            break;
        }
        case 21: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category21);
            RecordReaction(flags);
            break;
        }
        case 18: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category18);
            RecordReaction(flags);
            break;
        }
        case 19: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category19);
            RecordReaction(flags);
            break;
        }
        case 17: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category17);
            RecordReaction(flags);
            break;
        }
        case 22: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category22);
            RecordReaction(flags);
            break;
        }
        case 20: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category20);
            RecordReaction(flags);
            break;
        }
        case 9: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category9);
            RecordReaction(flags);
            break;
        }
        case 23: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category23);
            RecordReaction(flags);
            break;
        }
        case 12:
        case 13: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category12And13);
            RecordReaction(flags);
            break;
        }
        case 25: {
            u32 flags = collider->reactionFlags;
            Count(&((struct EnemyDefeatStatistics *)gGameState)->category25);
            RecordReaction(flags);
            break;
        }
    }
}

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

#define SKELETON_AWARD_DEFEAT(actor_, context_, motionFlags_)                                      \
    do {                                                                                           \
        Skeleton_RunDefeatScript(actor_);                                                          \
        if (!Masked16(motionFlags_, 0x4000) && (u32)((actor_)->base.category - 11) > 2)            \
            Bestiary_UnlockEntry(                                                                  \
                Bestiary_GetEntryForActor((actor_)->base.category, (actor_)->base.paletteOffset)); \
        Player_AddExperience((context_)->defeatExperience);                                        \
        Player_RefreshLifeState((actor_)->base.hitAttributes, (actor_)->base.fieldA1);             \
    } while (0)

#define SKELETON_RESTORE_ARMED(actor_, flags_, refresh_)                                           \
    do {                                                                                           \
        if (TestBits((flags_), 0x40)) {                                                            \
            MonsterInit_SetCategory((actor_), MONSTER_CATEGORY_SKELETON_ARMED);                    \
            if (refresh_) {                                                                        \
                Skeleton_InitializeCategoryProfile(actor_);                                        \
                Skeleton_InitVariantMotion(actor_);                                                \
            }                                                                                      \
        }                                                                                          \
    } while (0)

void Skeleton_UpdateDefeat(struct ChaseActor *actor)
{
    /* Allocation-only: reuse disjoint pointer and spark-priority lifetimes. */
    union {
        struct Skeleton *context;
        s32 one;
    } state = {actor->base.context};
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    u32 mask, test;
    u32 wrap = 1023;
    u32 bits = 3;
    s32 count = 4;
    s32 life = 20;
    s32 size = 2;
    union {
        u16 *flags;
        s32 one;
    } response;
    u32 *actionFlags;
    const u16 *lateTable;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, SKELETON_PROFILE_FINAL_DEFEAT);
        actor->base.restart = 0;
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
        SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
        SceneActorEffects_AdvanceSteps(actor, 4);
        SceneActorPlacement_PlayCategoryEventSound(actor);
        SceneActorReaction_ResetRouteControl(actor, &group->control);
        actor->base.colliderA.flags |= 4;
        if (actor->base.category == MONSTER_CATEGORY_SKELETON_GUARD)
            BURST(0);
        else if (actor->base.category == MONSTER_CATEGORY_SKELETON_ARMED)
            BURST(4);
        {
            u32 m = 0x1800;
            actor->base.placementFlags = m | actor->base.placementFlags;
        }
    }
    SceneActorTerrain_ClearCollisionTimers(&actor->base);
    /* Allocation-only: the bounded exit and this copy preserve the table lifetime. */
    lateTable = (const u16 *)actor;
    if (!actor->base.restart)
        return;
    actor->base.stepDone = 1;
    actor->base.attachmentTimer = 0;
    actor->base.colliderA.responseValue = 0;
    mask = 0x4000;
    test = actor->base.motionFlags & mask;
    response.flags = &actor->base.motionFlags;
    if (test) {
        Skeleton_RunDefeatScript(actor);
        {
            u32 t = *response.flags & mask;
            if (!t && (u32)(actor->base.category - 11) > 2)
                Bestiary_UnlockEntry(
                    Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
        }
        {
            struct ContactPosition range;
            u8 category;
            range.x = 80;
            range.y = 60;
            range.z = 60;
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0x20,
                                count, life, size, state.one = 1);
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0x40,
                                count, life, size, 1);
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0x5E,
                                count, life, size, 1);
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0x80,
                                count, life, size, 1);
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0xC4,
                                count, life, size, 1);
            SparkParticle_Spawn(&actor->base.body.position,
                                Skeleton_NextSparkCount(gRandomTable, wrap, bits), &range, 0xF0,
                                count, life, size, 1);
            category = actor->base.category;
            if (category == 4 || category == 1 || category == 5 || category == 7 || category == 6 ||
                category == 0x18 || category == 0x19)
                Sound_PlaySong(0xE5);
        }

        {
            u32 bound = (u8)(u32)actor;
            if ((s32)bound < 0)
                Sound_PlaySong((u32)lateTable);
        }
        SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
        SceneActorChase_SetState(actor, 3, 0, 0);
        {
            u32 m = 0x1000;
            actor->base.reactionFlags = m | actor->base.reactionFlags;
        }
        ActorShadow_Disable(actor->base.shadow);
        Trigger_ConsumePending(actor->base.receiver, 1);
        return;
    }

    if (actor->base.hitReactionFlags & 0x7F) {
        u32 hit = actor->base.hitAttributes & 0x100017;
        actionFlags = &state.context->actionFlags;
        if (hit)
            goto defeated;
    }
    {
        u32 m = 0x1800;
        u32 active = state.context->actionFlags & m;
        actionFlags = &state.context->actionFlags;
        if (SceneActorChase_Test(active, ~0))
            goto defeated;
    }

    SceneActorChase_SetControl(actor, SceneActorReaction_TickHiddenTimeout, 0x39);
    SceneActorChase_SetState(actor, 3, 0, 0);
    actor->base.health = 1;
    {
        u32 bit = 0x40;
        *response.flags &= ~bit;
        SKELETON_RESTORE_ARMED(actor, actionFlags, TRUE);
    }
    if (state.context->revivalDelay > 19999)
        SKELETON_AWARD_DEFEAT(actor, state.context, response.flags);
    else
        Player_AddExperience(state.context->downedExperience);
    {
        u32 m = 0x10;
        *actionFlags |= m;
    }
    Sound_PlaySong(0x3AD);
    goto finish;

defeated:
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    SceneActorChase_SetState(actor, 1, 0, 2);
    SKELETON_RESTORE_ARMED(actor, actionFlags, FALSE);
    SceneActorBehavior_CallTerrainScript(&actor->base);
    SKELETON_AWARD_DEFEAT(actor, state.context, response.flags);
    Count(&((struct EnemyDefeatStatistics *)gGameState)->lifetimeTotal);
    Count(&((struct EnemyDefeatStatistics *)gGameState)->total);
    RecordKill(&actor->base.colliderA, &actor->base.category);
    {
        struct ContactPosition range;
        u8 category;
        range.x = 80;
        range.y = 60;
        range.z = 60;
        lateTable = gRandomTable;
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0x20, count,
                            life, size, response.one = 1);
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0x40, count,
                            life, size, 1);
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0x5E, count,
                            life, size, 1);
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0x80, count,
                            life, size, 1);
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0xC4, count,
                            life, size, 1);
        SparkParticle_Spawn(&actor->base.body.position,
                            Skeleton_NextSparkCount(lateTable, wrap, bits), &range, 0xF0, count,
                            life, size, 1);
        category = actor->base.category;
        if (category == 4 || category == 1 || category == 5 || category == 7 || category == 6 ||
            category == 0x18 || category == 0x19)
            Sound_PlaySong(0xE5);
    }
    if (!SceneActorChase_Test(gEngineFlags, 0x4800) && !Skeleton_StatusFlags(actor, 0x800))
        SceneActorRecord_RecordPair(gScriptEntryProcedure, (u16)actor->base.body.id);

finish:
    ActorShadow_Disable(actor->base.shadow);
}
