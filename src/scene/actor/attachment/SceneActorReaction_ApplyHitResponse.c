#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_part_burst.h"
#include "global.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

#include "scene/actor/scene_actor_reset.h"
#include "engine/engine.h"

#include "scene/collision/scene_actor_damage_visibility.h"
#include "engine/runtime.h"
#include "engine/ram.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_drawable_flags.h"

void SceneActorAttachment_ReplaceResponseSlot(struct ChaseActor *, u32, u32, u32);
void SceneActorEffects_AdvanceSteps(u8 *, s32);

static inline u8 HitResponse_Test(u32 value)
{
    u8 matches = 0;
    if (value)
        matches = 1;
    return matches;
}
static inline void ShowDamage(struct ChaseActor *a)
{
    u32 buffer[2];
    s32 health = a->base.health;
    u32 max = (u16)a->base.defaultHealth;
    s32 kind = (s16)a->base.hudKind;
    s32 param = (s16)a->base.hudLabel;
    SceneHud_SetTimedState(a->base.body.id, health, max, kind, 0, param);
    ZeroFill8(buffer);
    if (a->base.reactionSoundVariant || !(a->base.hitAttributes & 0x20000))
        DamageNumberDisplay_Show(&a->base.colliderA, a->base.reactionSoundVariant, 0,
                                 &a->base.body.position, buffer, 1);
}

static inline struct ContactCollider *PrimaryCollider(struct ChaseActor *a)
{
    return &a->base.colliderA;
}
struct HitMotionFlags {
    s16 bits : 16;
};
static inline void MarkHitFlag(s16 bit, struct HitMotionFlags *flags)
{
    flags->bits = bit | flags->bits;
}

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

static inline s32 HitResponse_HalfHealth(s16 health)
{
    if (HitResponse_Test(health >= 0))
        return health >> 1;
    return -((-health) >> 1);
}

static inline struct SceneActorChaseTracking *ContactTracking(struct ChaseActor *actor)
{
    return &actor->base.tracking;
}

void SceneActorReaction_ApplyHitResponse(void *victim, s32 mode, struct ContactPosition *position,
                                         u32 heightOffset, s32 fullDamage, u32 unused)
{
    struct ChaseActor *a = victim;
    struct SceneActorChaseGroup *group = &a->group;
    struct ContactCollider *collider = &a->base.colliderA;
    s32 category;
    struct HitMotionFlags *motion;
    struct SceneActorRegistryControl *control;
    category = a->base.category;
    a->base.hitLockTimer = 0;

    if (SceneActorChase_MotionFlags(a, 0x2000))
        SceneActorEffects_SpawnContactParts((void *)a);
    {
        struct HitMotionFlags *field = (void *)SceneActorChase_MotionFlagsOf(a);
        s32 bits = ~0x2000;
        field->bits &= bits;
        motion = field;
    }
    switch (mode) {
        case 0:
        case 1: {
            struct ChaseActor *state = victim;
            if (a->base.controlKind != 0x15) {
                SceneActorTerrain_EnterState(a, 3, 0, 0);
                SceneActorTerrain_InstallControl(a, group->fadeControl, 0x15);
                a->base.hitLockTimer = 0;
                SceneActorChase_SetStatusFlags(a, 0x20000);
            }
            SceneActorChase_SetStatusFlags(a, 4);
            SceneActorChase_ClearWordFlags(&a->base.behaviorFlags, 0x400000);
            state->base.field2C2 = 0x40;
            state->group.common.gate.flags = 0;
            state->group.common.gate.counter = 0;
            SceneActorChase_ClearBits(&state->base.motionFlags, 0x380);
            {
                struct SceneActorChaseTracking *tracking = ContactTracking(victim);
                u32 mask = ~0x18;
                tracking->flags = mask & tracking->flags;
            }

            control = &state->group.common.control;
            if (SceneActorTurn_ActorFlags(victim, 0x200000)) {
                SceneActorChase_AndWordFlags(&state->base.statusFlags, ~0x1000000);
                HalfwordFlags_Clear(&state->base.motionFlags, 0x200);

                control->mode = 0;
                control->targetId = 0;
                control->timer = 0;
            }
            HalfwordFlags_Clear(&state->base.motionFlags, 0x400);
            state->group.turn.turnsRemaining = 0xFF;
            a->base.body.position = *position;
            a->base.body.position.y += heightOffset;
            if (a->base.drawableKind == 0)
                ((struct SceneActorRegistrySequenceDrawable *)a->base.drawable)->position =
                    a->base.body.position;
            else
                ((struct SceneActorRegistryTileDrawable *)a->base.drawable)->position =
                    a->base.body.position;
            SceneActorChase_OrReactionFlags(a, 0x2000);
            break;
        }
        case 2: {
            SceneActorChase_SetStatusFlags(a, 4);
            ActorShadow_Disable(a->base.shadow);
            ActorStatus_SetDrawableFlags(a, 1);
            if (fullDamage > 0) {
                a->base.heightOffset = 0;
                {
                    s32 damage = a->base.health;
                    collider->cost = damage;
                    a->base.reactionSoundVariant = damage;
                }
                a->base.health = 0;
                MarkHitFlag(8, motion);
                SceneActorChase_SetBehaviorFlags(a, 0x400);
                SceneActorChase_SetStatusFlags(a, 0xA0000);
                SceneActorAttachment_ReplaceResponseSlot(victim, 0, 0x7F, 0);
                SceneActorAttachment_ReplaceResponseSlot(victim, 1, 0x7F, 0);
                SceneActorAttachment_ReplaceResponseSlot(victim, 3, 0x7F, 0);
                SceneActorEffects_AdvanceSteps((u8 *)victim, 4);
                SceneActorTerrain_InstallControl(a, a->base.onDefeat, 0x11);
                SceneActorTerrain_EnterState(a, 3, 0, 0);
                if (SceneActorDamage_ShouldShow(a))
                    ShowDamage(a);
                SceneActorRecord_RecordDefeat(a);
                if (category == 4 || category == 1) {
                    struct ContactPosition range;
                    union HitSparkTable source = {0};
                    u32 first;
                    const u16 *samples;
                    range.x = 80;
                    range.y = 60;
                    range.z = 60;

                    source.encoded.offset = (u16)RANDOM_TABLE_ADDR;
                    source.encoded.page = (u8)(RANDOM_TABLE_ADDR >> 16);
                    source.encoded.region = (u8)(RANDOM_TABLE_ADDR >> 24);
                    samples = ReadSparkTable(&source);
                    first = SceneActorEffects_NextSparkCount(samples);
                    SceneActorEffects_SpawnDefeatSparks(a, &range, samples, first);
                    if (a->base.category == 4 || a->base.category == 1 || a->base.category == 5 ||
                        a->base.category == 7 || a->base.category == 6 || a->base.category == 24 ||
                        a->base.category == 25)
                        Sound_PlaySong(0xE5);
                }
            } else {
                s32 half, hp;
                s32 left;

                half = HitResponse_HalfHealth(a->base.health);
                collider->cost = half;
                a->base.reactionSoundVariant = half;
                hp = a->base.health;
                left = (s16)(hp - PrimaryCollider(a)->cost);
                if (left <= 0)
                    left = 0;
                a->base.health = left;
                if (SceneActorDamage_ShouldShow(a))
                    ShowDamage(a);
            }
            break;
        }
    }
}
