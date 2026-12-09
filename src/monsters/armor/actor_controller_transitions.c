#include "monsters/armor/actor_controller.h"
#include "effects/particles/scene_particle_burst_api.h"

void ActorController_UpdateNegativeTurnSpeed91(struct SceneCombatActor *actor)
{
    Armor_UpdateNegativeTurn(actor, 0x5b);
}

void ActorController_UpdatePositiveTurnSpeed32(struct SceneCombatActor *actor)
{
    Armor_UpdatePositiveTurn(actor, 0x20);
}

void ActorController_UpdateNegativeTurnSpeed32(struct SceneCombatActor *actor)
{
    Armor_UpdateNegativeTurn(actor, 0x20);
}

extern const u32 ActorController_ResetMotionAnimations[];

/* Tentative reset-motion transition; the optional argument sets speed to 120. */

void ActorController_UpdateResetMotionTransition(struct SceneCombatActor *actor, s32 setSpeed)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_ResetMotionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Armor_StartFullPaletteRestoreDelay(actor);
            if (setSpeed)
                actor->animationDuration = 120;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}

void ActorController_UpdateResetMotion(struct SceneCombatActor *actor)
{
    ActorController_UpdateResetMotionTransition(actor, 0);
}

void ActorController_UpdateFastMotionReset(struct SceneCombatActor *actor)
{
    ActorController_UpdateResetMotionTransition(actor, 1);
}

extern const u32 ActorController_AttackAnimations[];

extern const struct ContactPosition ActorController_AttackWindupColliderOffsets[], ActorController_AttackWindupColliderBounds[], ActorController_AttackSwingColliderOffsets[],
    ActorController_AttackSwingColliderBounds[];

void Collider_SetAttackPowerAndForce(void *, s32, s32);

static inline s32 ActorController_HalfAttack(s32 value)
{
    value <<= 11;
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

void ActorController_UpdateAttackCollider(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_AttackAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete != 0) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
                actor->colliderGroup.colliders[0].flags |= 4;
            }
            break;
    }
    switch (actor->animationEvent) {
        case 4: {
            struct ContactCollider *collider;
            u32 direction;
            actor->colliderGroup.colliders[0].flags &= ~4;
            {
                struct ContactCollider *attackCollider = &actor->colliderGroup.colliders[0];
                u32 mask = 0x60000;
                attackCollider->reactionFlags |= mask;
            }
            Collider_SetAttackPowerAndForce(&actor->colliderGroup.colliders[0],
                                            (u16)ActorController_HalfAttack((s16)actor->attack),
                                            50);
            direction = ((actor->heading + 0x60) >> 6) & 3;
            collider = &actor->colliderGroup.colliders[0];
            collider->bounds = *(ActorController_AttackWindupColliderBounds + direction);
            collider->offset = *(ActorController_AttackWindupColliderOffsets + direction);
            actor->colliderGroup.colliders[0].direction = actor->heading;
            break;
        }
        case 5: {
            struct ContactCollider *collider;
            u32 direction;
            direction = ((actor->heading + 0x60) >> 6) & 3;
            collider = &actor->colliderGroup.colliders[0];
            collider->bounds = *(ActorController_AttackSwingColliderBounds + direction);
            collider->offset = *(ActorController_AttackSwingColliderOffsets + direction);
            if (actor->animationFrame == 0)
                Sound_PlaySongChecked(0xBF);
            break;
        }
    }
}

extern const u32 ActorController_MovingAttackAnimations[];

extern const struct ContactPosition ActorController_MovingAttackColliderBounds, ActorController_MovingAttackColliderOffsets[];

extern const struct ContactPosition ActorController_MovingAttackBurstSpread;

void Camera_RequestShake(u32);

static inline s32 ActorController_TruncateFixed(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

void ActorController_UpdateMovingAttackCollider(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_MovingAttackAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Sound_PlaySongChecked(0xb9);
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 255;
                actor->actionReady = 1;
            }
            break;
    }
    switch (actor->animationEvent) {
        case 9: {
            struct ContactCollider *collider;
            const struct ContactPosition *offset;
            union ActorControllerPosition out;
            u32 direction;
            actor->shakeStrength = 0x3f;
            actor->colliderGroup.colliders[0].flags &= ~4;
            {
                struct ContactCollider *attackCollider = &actor->colliderGroup.colliders[0];
                u32 mask = 0x60000;
                attackCollider->reactionFlags |= mask;
            }
            Collider_SetAttackPowerAndForce(
                &actor->colliderGroup.colliders[0],
                (u16)ActorController_TruncateFixed((s16)actor->attack << 12), 100);
            collider = &actor->colliderGroup.colliders[0];
            collider->bounds = ActorController_MovingAttackColliderBounds;
            direction = ((actor->heading + 0x60) >> 6) & 3;
            collider->offset = *(ActorController_MovingAttackColliderOffsets + direction);
            actor->colliderGroup.colliders[0].direction = actor->heading;
            offset = ActorController_MovingAttackColliderOffsets + direction;
            {
                s16 *dest = out.components;
                const struct ContactPosition *right = &actor->navigation.referencePosition;
                dest[0] = right->x + offset->x;
                dest[1] = right->y + offset->y;
                dest[2] = right->z + offset->z;
            }
            SceneParticleBurst_CreateWithPause(&out.position, 0, &ActorController_MovingAttackBurstSpread, 15, 1, 0);
            if (actor->animationFrame == 0)
                Sound_PlaySongChecked(0xba);
            break;
        }
        case 11: {
            struct ContactCollider *attackCollider = &actor->colliderGroup.colliders[0];
            u32 mask = 0xfff9ffff;
            attackCollider->reactionFlags &= mask;
        }
            Collider_SetAttackPowerAndForce(
                &actor->colliderGroup.colliders[0],
                (u16)ActorController_TruncateFixed((s16)actor->attack << 11), 50);
            break;
        case 14:
            actor->colliderGroup.colliders[0].flags |= 4;
            break;
    }
    if (actor->shakeStrength) {
        Camera_RequestShake(actor->shakeStrength);
        actor->shakeStrength--;
    }
}

void ActorController_UpdateMovementVelocity(struct SceneCombatActor *actor)
{
    ActorController_UpdateMovingAttackCollider(actor);
    if ((u16)(actor->animationEvent - 7) <= 4) {
        actor->flags |= 0x20;
        ActorController_SetMotion(&actor->velocity, actor->heading, 25);
    } else
        actor->flags &= ~0x20;
}

void ActorController_UpdateDecayingVelocity(struct SceneCombatActor *actor)
{
    ActorController_UpdateMovingAttackCollider(actor);
    ActorController_SetMotion(&actor->velocity, actor->heading, 20 >> (actor->actionCounter >> 1));
    if (actor->velocity.x || actor->velocity.z) {
        actor->flags |= 0x20;
        return;
    }
    actor->flags &= ~0x20;
}

extern const u32 ActorController_HeavyAttackAnimation[], ActorController_HeavyAttackFollowAnimation[];

extern const struct ContactPosition ActorController_HeavyAttackColliderBounds[], ActorController_HeavyAttackColliderOffsets[];

extern const u8 ActorController_HeavyAttackColliderDirections[];

extern const struct ContactPosition ActorController_AttackWindupColliderOffsets[];

extern const struct ContactPosition ActorController_AttackWindupColliderBounds[];

extern const struct ContactPosition ActorController_AttackSwingColliderOffsets[];

extern const struct ContactPosition ActorController_AttackSwingColliderBounds[];

void Armor_StartFastWhiteFade(struct SceneCombatActor *);

void Armor_StartPaletteTransition(struct SceneCombatActor *);

static inline s32 ActorController_ScaleHeavyAttack(s32 attack)
{
    s32 scaledAttack = 0xaaa * attack;
    return scaledAttack >= 0 ? scaledAttack >> 12 : -((-scaledAttack) >> 12);
}

void ActorController_UpdateHeavyAttackCollider(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, ActorController_HeavyAttackAnimation);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectPairedColliders(actor);
            {
                struct ActorControllerMotion *motion = &actor->colliderGroup.motion;
                u32 one = 1;
                motion->flags |= one;
            }
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                struct ContactCollider *collider;
                Armor_SetAnimationFromStart(actor, ActorController_HeavyAttackFollowAnimation);
                actor->actionPhase++;
                actor->actionReady = 1;
                ActorController_SetColliderFlags(&actor->colliderGroup.colliders[2], 4);
                ActorController_ClearColliderFlags(&actor->colliderGroup.colliders[1], 4);
                ActorController_ClearColliderFlags(&actor->colliderGroup.colliders[3], 4);
                ActorController_ClearColliderFlags(&actor->colliderGroup.colliders[0], 4);
                {
                    struct ActorControllerMotion *motion;
                    (&actor->colliderGroup.motion)->flags |= 1;
                }
                actor->flags &= ~0x20;
                {
                    struct ActorControllerColliderGroup *group = &actor->colliderGroup;
                    struct ContactCollider *attackCollider;
                    u32 mask;
                    attackCollider = &group->colliders[0];
                    mask = 0x60000;
                    attackCollider->reactionFlags |= mask;
                    collider = attackCollider;
                }
                Collider_SetAttackPowerAndForce(
                    collider, (u16)ActorController_ScaleHeavyAttack((s16)actor->attack), 80);
            }
            break;
        case 2:
            if (actor->animationStatus & 1)
                actor->actionReady = 1;
            else
                actor->actionReady = 0;
            break;
    }
    if (actor->actionPhase) {
        u32 frame = actor->animationEvent;
        struct ContactCollider *collider = &actor->colliderGroup.colliders[0];
        collider->bounds = *(ActorController_HeavyAttackColliderBounds + frame);
        collider->offset = *(ActorController_HeavyAttackColliderOffsets + frame);
        actor->colliderGroup.colliders[0].direction = ActorController_HeavyAttackColliderDirections[frame];
        if (frame == 3 && actor->animationFrame == 0)
            Sound_PlaySongChecked(0xbe);
    }
}

extern const u32 ActorController_FixedTransitionAnimation[];

void ActorController_UpdateFixedAnimationTransition(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *render;
    u32 one;
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, ActorController_FixedTransitionAnimation);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectPairedColliders(actor);
            render = &actor->colliderGroup.motion;
            one = 1;
            render->flags |= one;
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
                actor->heading = 0x40;
            }
            break;
    }
}

extern u32 ActorController_FadeTransitionAnimations[];

extern u32 ActorController_FadeTransitionFollowAnimations[];

void ActorController_UpdateFadeAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_FadeTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(actor,
                                            &ActorController_FadeTransitionFollowAnimations[((actor->heading + 0x60) >> 6) & 3]);
                actor->actionPhase++;
                actor->actionCounter = 0;
                Armor_StartFastWhiteFade(actor);
            } else
                break;
        case 2:
            if (actor->actionCounter > 7) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}

extern u32 ActorController_SoundedTransitionAnimations[];

extern u32 ActorController_SoundedTransitionFollowAnimations[];

void ActorController_UpdateSoundedAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_SoundedTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(actor,
                                            &ActorController_SoundedTransitionFollowAnimations[((actor->heading + 0x60) >> 6) & 3]);
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}

extern u32 ActorController_PaletteTransitionAnimations[];

void ActorController_UpdatePaletteAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_PaletteTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags &= ~0x20;
            Armor_StartPaletteTransition(actor);
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}

extern const u32 ActorController_LayeredTransitionAnimations[];

extern const u32 ActorController_LayeredTransitionFollowAnimations[];

void ActorController_UpdateLayeredAnimationTransition(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *render;
    u32 one;
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &ActorController_LayeredTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Sound_PlaySongChecked(0xc1);
            ActorController_SelectPairedColliders(actor);
            render = &actor->colliderGroup.motion;
            one = 1;
            render->flags |= one;
            actor->flags &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(actor,
                                            &ActorController_LayeredTransitionFollowAnimations[((actor->heading + 0x60) >> 6) & 3]);
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}

extern const u32 DirectionalActor_SequenceAnimations[];

void DirectionalActor_UpdateSequence(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &DirectionalActor_SequenceAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Armor_StartPaletteTransition(actor);
            break;
        case 1:
            if (actor->animationComplete != 0) {
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}
