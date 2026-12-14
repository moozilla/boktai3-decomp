#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/areas/area_effect_link.h"
#include "engine/engine.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/collision/collision_response.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_availability.h"
#include "monsters/bat.h"
void SceneHud_SetTimedState(u32, s32, s32, s32, s32, s32);
void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);
void Bat_ResumeFlight(void *);
static inline u8 Bat_TestFlags(struct Bat *bat, u32 mask)
{
    if (bat->flags & mask)
        return 1;
    return 0;
}
static inline void Bat_SetFlags(struct Bat *bat, u32 mask)
{
    bat->flags |= mask;
}
static inline void SetMotion(struct SceneActorChaseTracking *motion, u32 mask)
{
    u32 value = mask;
    value |= motion->flags;
    motion->flags = value;
}
/*
 * The bat's attack collider touched something. Palette variants 1 and 12..15 heal by the damage
 * dealt. The attack collider goes off; a bat already pursuing (tracking flag 8) retreats
 * (Bat_UpdateRetreat), otherwise it takes off again.
 */
void Bat_OnAttackHit(struct ContactCollider *source, struct ContactCollider *inputHit,
                     struct ChaseActor *input)
{
    union {
        struct ContactCollider *collider;
        u32 amount;
    } contact;
    struct ChaseActor *actor;
    struct SceneActorChaseTracking *motion;
    contact.collider = inputHit;
    if (inputHit->contactFlags != 1)
        return;
    actor = input;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if ((!SceneActor_ActionsBlocked(input)) && (contact.collider->contactFlags & 15)) {
        input->base.spottedObjectId = contact.collider->collisionId;
        SceneActorChase_AndWordFlags(&input->base.statusFlags, ~ROOM_ACTOR_STATUS_INTERACTING);
    }
    Collision_CalculateDamageResponse(source, contact.collider);
    {
        u32 type = actor->base.paletteOffset;
        if ((type == 1 || (type >= 12 && type <= 15)) && contact.collider->cost) {
            s16 *healthPtr = &actor->base.health;
            s32 health;
            struct ContactCollider *recovery;
            u16 amount;
            s32 healed;
            u16 *maximum;
            health = *healthPtr;
            amount = contact.collider->cost;
            healed = health + amount;
            maximum = (u16 *)&actor->base.defaultHealth;

            if (healed > (*maximum)) {
                struct ContactCollider *local = &actor->base.colliderA;
                local->cost = *maximum - health;
                {
                    s32 cap = *((s16 *)maximum);
                    recovery = local;
                    if (cap <= 0)
                        cap = 0;
                    *healthPtr = cap;
                }
            } else {
                struct ContactCollider *local = &actor->base.colliderA;
                local->cost = amount;
                {
                    u16 *output = (u16 *)healthPtr;
                    u32 oldHealth = *output;
                    contact.amount = contact.collider->cost;
                    *output = oldHealth + contact.amount;
                }
                recovery = local;
            }
            actor->base.reactionSoundVariant = recovery->cost;
            if (actor->base.reactionSoundVariant && SceneActorDamage_ShouldShow(actor)) {
                struct ContactPosition offset;
                s32 hp = actor->base.health;
                u32 max = (u16)actor->base.defaultHealth;
                s32 kind = (s16)actor->base.hudKind;
                s32 param = (s16)actor->base.hudLabel;
                SceneHud_SetTimedState(actor->base.body.id, hp, max, kind, 0, param);
                ZeroFill8(&offset);
                if (actor->base.reactionSoundVariant || (!(actor->base.hitAttributes & 0x20000)))
                    DamageNumberDisplay_Show(recovery, actor->base.reactionSoundVariant, 1,
                                             &actor->base.body.position, &offset, 1);
            }
        }
    }
    {
        struct ContactCollider *attackCollider = &actor->base.colliderB;
        attackCollider->flags |= CONTACT_COLLIDER_DISABLED;
    }
    SceneActorChase_AndWordFlags(&((struct Bat *)actor->base.context)->flags, ~BAT_FLAG_DIVING);
    if (Bat_TestFlags(actor->base.context, BAT_FLAG_RETREATING))
        return;
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    motion = &actor->base.tracking;
    if (SceneActorChase_TrackingFlags(motion, 8)) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, 1);
        Bat_SetFlags(actor->base.context, BAT_FLAG_RETREATING);
    } else {
        SetMotion(motion, 8);
        SceneActorChase_SetMotionFlags(actor, 0x100);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 3);
        Bat_ResumeFlight(actor);
    }
}
