#ifndef GUARD_ACTOR_CONTROLLER_H
#define GUARD_ACTOR_CONTROLLER_H
#include "monsters/armor/scene_combat_actor.h"
#include "monsters/armor/scene_combat_colliders.h"
#include "engine/engine.h"
#include "engine/ram.h"
/* Start an action: TryBeginState when the running one is interruptible and differs,
 * TryStartAction when it is interruptible, ForceAction always. */
s32 DirectionalActor_TryBeginState(struct SceneCombatActor *, u32);
s32 Armor_TryStartAction(struct SceneCombatActor *, s32);
s32 ActorController_ForceAction(struct SceneCombatActor *, u8);
s32 ActorController_SetBehavior(struct SceneCombatActor *, s32);
u32 ActorController_SetBehaviorIfFinished(struct SceneCombatActor *, u32);
u32 ActorController_StartAlternateTurn(struct SceneCombatActor *, u32);
u32 ActorController_StartTurn(struct SceneCombatActor *, u32);
u32 Armor_StartFastTurn(struct SceneCombatActor *, u32);
u32 Armor_StartFasterTurn(struct SceneCombatActor *, u32);
u32 Armor_StartSlowTurn(struct SceneCombatActor *, u32);
u32 ActorController_IsNearTarget(struct SceneCombatActor *);
void ActorController_UpdateTargetMovement(struct SceneCombatActor *, s32, s32);
void Armor_UpdatePositiveTurn(struct SceneCombatActor *, s32);
void Armor_UpdateNegativeTurn(struct SceneCombatActor *, s32);
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_StartFullPaletteRestoreDelay(struct SceneCombatActor *);
void ArmorActor_UpdateFixedSpeedMotion(struct SceneCombatActor *);
void ActorController_UpdateResetMotionTransition(struct SceneCombatActor *, s32);
union ActorControllerPosition {
    struct ContactPosition position;
    s16 components[4];
};
void ActorController_UpdateMovingAttackCollider(struct SceneCombatActor *);
static inline void ActorController_ClearColliderFlags(struct ContactCollider *collider, u32 flags)
{
    collider->flags &= ~flags;
}

static inline void ActorController_SetColliderFlags(struct ContactCollider *collider, u32 flags)
{
    collider->flags |= flags;
}

/* Attack startup uses colliders one and three. The actor cannot be
 * targeted in this profile and leaves strafe mode. */
static inline void ActorController_SelectPairedColliders(struct SceneCombatActor *actor)
{
    struct ContactCollider *collider;

    collider = &actor->colliderGroup.colliders[2];
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    ActorController_ClearColliderFlags(&actor->colliderGroup.colliders[1],
                                       CONTACT_COLLIDER_DISABLED);
    ActorController_ClearColliderFlags(&actor->colliderGroup.colliders[3],
                                       CONTACT_COLLIDER_DISABLED);
    collider = &actor->colliderGroup.colliders[0];
    collider->flags |= CONTACT_COLLIDER_DISABLED;
    MotionTarget_SetFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
    actor->flags &= ~ARMOR_FLAG_MOVING;
}

static inline s32 ActorController_TruncateMotion(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

static inline void ActorController_SetMotion(struct ContactPosition *velocity, s32 angle, s32 speed)
{
    velocity->x = ActorController_TruncateMotion(gSineTable[(angle + 64) & 255] * speed);
    velocity->y = 0;
    velocity->z = ActorController_TruncateMotion(gSineTable[angle] * speed);
}

#endif
