#include "monsters/armor/scene_combat_colliders.h"
#include "system/game_state/game_state.h"
#include "engine/video/anim_sprite.h"

extern struct GameState *gGameState;

/* tentative: 4-state break-apart sequence with particles and camera shake */

static const struct ArmorAnimationRequest sActorControllerBreakApartAnimations[4] = {
    {0x13}, {0x16}, {0x16, 1}, {0x13, 1}};
static const struct ArmorAnimationRequest sActorControllerBreakApartFollowAnimations[4] = {
    {0x14, 0, 1}, {0x17, 0, 1}, {0x17, 1, 1}, {0x14, 1, 1}};
static const struct ContactPosition sActorControllerBreakApartColliderOffset = {0, 128};
static const struct ContactPosition sActorControllerBreakApartColliderBounds = {640, 128, 640};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Sound_PlaySongChecked(u32 a);
void ActorPalette_BeginTransition(void *);
void ActorPalette_Reset(void *);
void Anim_UnlinkFromList(void *, u32);
void ScaledShadow_Disable(void *);
void Armor_SpawnDirectionalParticleFan(void *);
void ActorMarker_InitMovingSprite(void *);
void SceneCombatActor_SpawnBouncingEffect(void *);
void ActorMarker_LaunchFragments(void *, u32);
void SpriteColliderGroup_ResetActiveParts(void *);
void Collider_SetAttackPowerAndForce(void *, u32, u32);
u16 Math_Atan2(s32, s32);
void Armor_SpawnRandomDirectionalParticle(void *);
void Camera_RequestShake(u32);

static inline s32 FixToInt(s32 x)
{
    return x >= 0 ? x >> 12 : -(-x >> 12);
}

void ActorController_UpdateBreakApartTransition(struct SceneCombatActor *actor)
{
    struct ContactCollider *collider;

    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sActorControllerBreakApartAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            {
                struct ActorControllerMotion *motion = &actor->colliderGroup.motion;
                u32 one = 1;
                motion->flags |= one;
            }
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete) {
                Armor_SetAnimationFromStart(
                    actor,
                    &sActorControllerBreakApartFollowAnimations[((actor->heading + 0x60) >> 6) &
                                                                3]);
                actor->actionPhase++;
                actor->actionReady = 0;
                actor->actionCounter = 0;
                ActorPalette_BeginTransition(actor);
            }
            break;
        case 2:
            if (actor->actionCounter < 30)
                break;
            actor->flags |= 0x80;
            ActorPalette_Reset(actor);
            actor->anim.flags |= 1;
            Anim_UnlinkFromList(&actor->anim, 0);
            ScaledShadow_Disable((u8 *)actor + 0x114);
            Armor_SpawnDirectionalParticleFan(actor);
            Armor_SpawnDirectionalParticleFan(actor);
            Armor_SpawnDirectionalParticleFan(actor);
            ActorMarker_InitMovingSprite(actor);
            SceneCombatActor_SpawnBouncingEffect(actor);
            ActorMarker_LaunchFragments(actor, 1);
            SpriteColliderGroup_ResetActiveParts(&actor->parts);
            actor->actionPhase++;
            actor->actionCounter = 0;
            SceneCombatActor_SelectAttackCollider(actor);
            actor->shakeStrength = 20;
            actor->colliderGroup.colliders[0].flags &= ~4;
            {
                struct ContactCollider *attack = &actor->colliderGroup.colliders[0];
                u32 mask = 0x40000;
                attack->reactionFlags |= mask;
                collider = attack;
            }
            Collider_SetAttackPowerAndForce(collider, (u16)FixToInt((s16)actor->attack << 12), 100);
            collider = &actor->colliderGroup.colliders[0];
            collider->bounds = sActorControllerBreakApartColliderBounds;
            collider->offset = sActorControllerBreakApartColliderOffset;
            actor->colliderGroup.colliders[0].direction =
                Math_Atan2(gGameState->positionX - actor->navigation.referencePosition.x,
                           gGameState->positionZ - actor->navigation.referencePosition.z);
            /* fall through */
        case 3:
            if ((actor->actionCounter & 3) == 0) {
                Armor_SpawnRandomDirectionalParticle(actor);
                Sound_PlaySongChecked(0x16E);
            }
            if (actor->actionCounter >= 30) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
                actor->colliderGroup.colliders[1].flags |= 4;
                actor->colliderGroup.colliders[0].flags |= 4;
            }
            break;
    }
    if (actor->shakeStrength) {
        Camera_RequestShake(0x80);
        actor->shakeStrength--;
    }
}
