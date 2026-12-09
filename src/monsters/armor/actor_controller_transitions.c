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
static const struct ArmorAnimationRequest sActorControllerResetMotionAnimations[4] = {
    {0xA}, {0xB}, {0xB, 1}, {0xA, 1}};

/* Tentative reset-motion transition; the optional argument sets speed to 120. */

void ActorController_UpdateResetMotionTransition(struct SceneCombatActor *actor, s32 setSpeed)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sActorControllerResetMotionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Armor_StartFullPaletteRestoreDelay(actor);
            if (setSpeed)
                actor->animationDuration = 120;
            SceneCombatActor_SelectFirstCollider(actor);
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

static const struct ArmorAnimationRequest sActorControllerAttackAnimations[4] = {
    {0xC}, {0xD}, {0xD, 1}, {0xC, 1}};
static const struct ContactPosition sActorControllerAttackWindupColliderOffsets[] = {
    {100, 150, -175}, {175, 150, 100}, {100, 150, 175}, {-175, 150, 100}};
static const struct ContactPosition sActorControllerAttackWindupColliderBounds[] = {
    {300, 150, 225}, {225, 150, 300}, {300, 150, 225}, {225, 150, 300}};
static const struct ContactPosition sActorControllerAttackSwingColliderOffsets[] = {
    {300, 150, -175}, {175, 150, 300}, {300, 150, 175}, {-175, 150, 300}};
static const struct ContactPosition sActorControllerAttackSwingColliderBounds[] = {
    {100, 150, 225}, {225, 150, 100}, {100, 150, 225}, {225, 150, 100}};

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
            Armor_SetAnimationFromStart(
                actor, &sActorControllerAttackAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SelectFirstCollider(actor);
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
            collider->bounds = *(sActorControllerAttackWindupColliderBounds + direction);
            collider->offset = *(sActorControllerAttackWindupColliderOffsets + direction);
            actor->colliderGroup.colliders[0].direction = actor->heading;
            break;
        }
        case 5: {
            struct ContactCollider *collider;
            u32 direction;
            direction = ((actor->heading + 0x60) >> 6) & 3;
            collider = &actor->colliderGroup.colliders[0];
            collider->bounds = *(sActorControllerAttackSwingColliderBounds + direction);
            collider->offset = *(sActorControllerAttackSwingColliderOffsets + direction);
            if (actor->animationFrame == 0)
                Sound_PlaySongChecked(0xBF);
            break;
        }
    }
}

static const struct ArmorAnimationRequest sActorControllerMovingAttackAnimations[4] = {
    {0x11}, {0x12}, {0x12, 1}, {0x11, 1}};
static const struct ContactPosition sActorControllerMovingAttackColliderOffsets[] = {
    {200, 0, -400}, {350, 0, 50}, {50, 0, 350}, {-400, 0, 200}};
static const struct ContactPosition sActorControllerMovingAttackColliderBounds = {150, 150, 150};

static const struct ContactPosition sActorControllerMovingAttackBurstSpread = {200, 0, 200};

void Camera_RequestShake(u32);

static inline s32 ActorController_TruncateFixed(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

void ActorController_UpdateMovingAttackCollider(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sActorControllerMovingAttackAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            Sound_PlaySongChecked(0xb9);
            SceneCombatActor_SelectFirstCollider(actor);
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
            collider->bounds = sActorControllerMovingAttackColliderBounds;
            direction = ((actor->heading + 0x60) >> 6) & 3;
            collider->offset = *(sActorControllerMovingAttackColliderOffsets + direction);
            actor->colliderGroup.colliders[0].direction = actor->heading;
            offset = sActorControllerMovingAttackColliderOffsets + direction;
            {
                s16 *dest = out.components;
                const struct ContactPosition *right = &actor->navigation.referencePosition;
                dest[0] = right->x + offset->x;
                dest[1] = right->y + offset->y;
                dest[2] = right->z + offset->z;
            }
            SceneParticleBurst_CreateWithPause(&out.position, 0,
                                               &sActorControllerMovingAttackBurstSpread, 15, 1, 0);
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

static const struct ArmorAnimationRequest sActorControllerHeavyAttackAnimation = {0xE};
static const struct ArmorAnimationRequest sActorControllerHeavyAttackFollowAnimation = {0xF, 0, 1};
static const struct ContactPosition sActorControllerHeavyAttackColliderOffsets[] = {
    {0, 0, 250},  {-250, 0, 250}, {-250}, {-250, 0, -250},
    {0, 0, -250}, {250, 0, -250}, {250},  {250, 0, 250}};
static const struct ContactPosition sActorControllerHeavyAttackColliderBounds[] = {
    {205, 150, 200}, {200, 150, 200}, {200, 150, 205}, {200, 150, 200},
    {205, 150, 200}, {200, 150, 200}, {200, 150, 205}, {200, 150, 200}};

static const u8 sActorControllerHeavyAttackColliderDirections[] = {0x40, 0x60, 0x80, 0xA0,
                                                                   0xC0, 0xE0, 0x0,  0x20};

extern const struct ContactPosition sActorControllerAttackWindupColliderOffsets[];

extern const struct ContactPosition sActorControllerAttackWindupColliderBounds[];

extern const struct ContactPosition sActorControllerAttackSwingColliderOffsets[];

extern const struct ContactPosition sActorControllerAttackSwingColliderBounds[];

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
            Armor_SetAnimationFromStart(actor, &sActorControllerHeavyAttackAnimation);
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
                Armor_SetAnimationFromStart(actor, &sActorControllerHeavyAttackFollowAnimation);
                actor->actionPhase++;
                actor->actionReady = 1;
                collider = &actor->colliderGroup.colliders[2];
                collider->flags |= CONTACT_COLLIDER_DISABLED;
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
        collider->bounds = *(sActorControllerHeavyAttackColliderBounds + frame);
        collider->offset = *(sActorControllerHeavyAttackColliderOffsets + frame);
        actor->colliderGroup.colliders[0].direction =
            sActorControllerHeavyAttackColliderDirections[frame];
        if (frame == 3 && actor->animationFrame == 0)
            Sound_PlaySongChecked(0xbe);
    }
}
static const struct ArmorAnimationRequest sActorControllerFixedTransitionAnimation = {0x10};

void ActorController_UpdateFixedAnimationTransition(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *render;
    u32 one;
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(actor, &sActorControllerFixedTransitionAnimation);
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
static const struct ArmorAnimationRequest sActorControllerFadeTransitionAnimations[4] = {
    {0x13}, {0x16}, {0x16, 1}, {0x13, 1}};
static const struct ArmorAnimationRequest sActorControllerFadeTransitionFollowAnimations[4] = {
    {0x14, 0, 1}, {0x17, 0, 1}, {0x17, 1, 1}, {0x14, 1, 1}};

void ActorController_UpdateFadeAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerFadeTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SelectFirstCollider(actor);
            actor->flags &= ~0x20;
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(
                    actor,
                    &sActorControllerFadeTransitionFollowAnimations[((actor->heading + 0x60) >> 6) &
                                                                    3]);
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
static const struct ArmorAnimationRequest sActorControllerSoundedTransitionAnimations[4] = {
    {0x13}, {0x16}, {0x16, 1}, {0x13, 1}};
static const struct ArmorAnimationRequest sActorControllerSoundedTransitionFollowAnimations[4] = {
    {0x14, 0, 1}, {0x17, 0, 1}, {0x17, 1, 1}, {0x14, 1, 1}};

void ActorController_UpdateSoundedAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerSoundedTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SelectFirstCollider(actor);
            actor->flags &= ~0x20;
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(actor,
                                            &sActorControllerSoundedTransitionFollowAnimations
                                                [((actor->heading + 0x60) >> 6) & 3]);
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}
static const struct ArmorAnimationRequest sActorControllerPaletteTransitionAnimations[4] = {
    {0x15}, {0x18}, {0x18, 1}, {0x15, 1}};

void ActorController_UpdatePaletteAnimationTransition(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerPaletteTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SelectFirstCollider(actor);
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
static const struct ArmorAnimationRequest sActorControllerLayeredTransitionAnimations[4] = {
    {0x13}, {0x16}, {0x16, 1}, {0x13, 1}};
static const struct ArmorAnimationRequest sActorControllerLayeredTransitionFollowAnimations[4] = {
    {0x14, 0, 1}, {0x17, 0, 1}, {0x17, 1, 1}, {0x14, 1, 1}};

void ActorController_UpdateLayeredAnimationTransition(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *render;
    u32 one;
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerLayeredTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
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
                                            &sActorControllerLayeredTransitionFollowAnimations
                                                [((actor->heading + 0x60) >> 6) & 3]);
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}
static const struct ArmorAnimationRequest sDirectionalActorSequenceAnimations[4] = {
    {0x15}, {0x18}, {0x18, 1}, {0x15, 1}};

void DirectionalActor_UpdateSequence(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sDirectionalActorSequenceAnimations[((actor->heading + 0x60) >> 6) & 3]);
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
