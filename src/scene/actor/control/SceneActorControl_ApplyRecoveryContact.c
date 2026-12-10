#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
// confidence=low: contact healing updates health feedback and selects a recovery phase.
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/areas/area_effect_link.h"
#include "engine/engine.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/collision/collision_response.h"
#include "scene/motion/scene_actor_availability.h"
void SceneHud_SetTimedState(u32, s32, s32, s32, s32, s32);
void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);
void SceneActorControl_ResetCollisionPhase(void *);
struct RecoveryContextView {
    u8 unknown0[0x3D0];
    u32 controlAddress;
};
static inline struct SceneActorControlState *LocalState(struct ChaseActor *a)
{
    return (struct SceneActorControlState *)((struct RecoveryContextView *)a)->controlAddress;
}
static inline u32 *ControlFlags(struct SceneActorControlState *state)
{
    return &state->flags3D4;
}
static inline u8 TestFlags(struct SceneActorControlState *state, u32 mask)
{
    if (*ControlFlags(state) & mask)
        return 1;
    return 0;
}
static inline void Set32(struct SceneActorControlState *state, u32 mask)
{
    *ControlFlags(state) |= mask;
}
static inline void SetMotion(struct SceneActorChaseTracking *motion, u32 mask)
{
    u32 value = mask;
    value |= motion->flags;
    motion->flags = value;
}
void SceneActorControl_ApplyRecoveryContact(struct SceneActorBehaviorContactView *source,
                                            struct SceneActorBehaviorContactView *inputHit,
                                            struct ChaseActor *input)
{
    struct ContactCollider *contact = (void *)inputHit;
    struct ChaseActor *a;
    struct SceneActorChaseTracking *motion;
    if (contact->contactFlags != 1)
        return;
    a = input;
    if (SceneActor_ActionsBlocked(a))
        return;
    if ((!SceneActor_ActionsBlocked(input)) && (contact->contactFlags & 15)) {
        input->base.counter304 = contact->collisionId;
        SceneActorChase_AndWordFlags(&input->base.statusFlags, ~0x1000000);
    }
    Collision_CalculateDamageResponse((void *)source, contact);
    {
        u32 type = a->base.paletteOffset;
        if ((type == 1 || (type >= 12 && type <= 15)) && contact->cost) {
            s16 *healthPtr = &a->base.health;
            u32 priorHealth = (u32)*healthPtr;
            s16 signedHealth = (s16)priorHealth;
            u16 amount = contact->cost;
            s32 healed = signedHealth + amount;
            u16 maximum = (u16)a->base.defaultHealth;
            struct ContactCollider *recovery;

            if (healed > maximum) {
                struct ContactCollider *local = &a->base.colliderA;
                local->cost = maximum - (u16)priorHealth;
                {
                    s32 cap = a->base.defaultHealth;
                    recovery = local;
                    if (cap <= 0)
                        cap = 0;
                    *healthPtr = cap;
                }
            } else {
                struct ContactCollider *local = &a->base.colliderA;
                local->cost = amount;
                *healthPtr = contact->cost + *healthPtr;
                recovery = local;
            }
            a->base.reactionSoundVariant = recovery->cost;
            if (a->base.reactionSoundVariant && SceneActorDamage_ShouldShow(a)) {
                u32 buffer[2];
                s32 hp = a->base.health;
                u32 max = (u16)a->base.defaultHealth;
                s32 kind = (s16)a->base.hudKind;
                s32 param = (s16)a->base.hudLabel;
                SceneHud_SetTimedState(a->base.body.id, hp, max, kind, 0, param);
                ZeroFill8(buffer);
                if (a->base.reactionSoundVariant || (!(a->base.hitAttributes & 0x20000)))
                    DamageNumberDisplay_Show(recovery, a->base.reactionSoundVariant, 1,
                                             &a->base.body.position, buffer, 1);
            }
        }
    }
    {
        struct ContactCollider *c = &a->base.colliderB;
        c->flags |= 4;
    }
    SceneActorChase_AndWordFlags(&LocalState(a)->flags3D4, ~8);
    if (TestFlags(LocalState(a), 4))
        return;
    SceneActorTerrain_InstallControl(a, SceneActorControl_OnIdle, 16);
    motion = &a->base.tracking;
    if (SceneActorChase_TrackingFlags(motion, 8)) {
        SceneActorTerrain_EnterState(a, 0, 2, 1);
        Set32((struct SceneActorControlState *)((struct RecoveryContextView *)a)->controlAddress,
              4);
    } else {
        SetMotion(motion, 8);
        SceneActorChase_SetMotionFlags(a, 0x100);
        SceneActorTerrain_EnterState(a, 0, 0, 3);
        SceneActorControl_ResetCollisionPhase(a);
    }
}
