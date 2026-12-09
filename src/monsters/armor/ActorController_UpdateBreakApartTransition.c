#include "monsters/armor/scene_combat_actor.h"
#include "system/game_state/game_state.h"

extern struct GameState *gGameState;

/* tentative: 4-state break-apart sequence with particles and camera shake */

extern u32 gActorControllerBreakApartAnimations[];
extern u32 gActorControllerBreakApartFollowAnimations[];
extern struct ContactPosition gActorControllerBreakApartColliderOffset;
extern struct ContactPosition gActorControllerBreakApartColliderBounds;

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

static inline void SetLayers(u8 *p)
{
    u32 four = 4;
    ((struct ContactCollider *)(p + 0x238))->flags |= four;
    ((struct ContactCollider *)(p + 0x1E4))->flags |= four;
    ((struct ContactCollider *)(p + 0x28C))->flags |= four;
    ((struct ContactCollider *)(p + 0x190))->flags &= ~four;
    {
        struct ActorControllerMotion *render = (void *)(p + 0x180);
        render->flags |= 1;
    }
    *(u16 *)(p + 0xB32) &= ~0x20;
}

void Collider_SetAttackPowerAndForce(void *, u32, u32);
static inline s32 FixToInt(s32 x)
{
    return x >= 0 ? x >> 12 : -(-x >> 12);
}

void ActorController_UpdateBreakApartTransition(struct SceneCombatActor *actor)
{
    u8 *p = (void *)actor;
    u8 st = *(p + 0xB40);

    switch (st) {
        case 0:
            Armor_SetAnimationFromStart(actor, &gActorControllerBreakApartAnimations[((actor->heading + 0x60) >> 6) & 3]);
            (*(p + 0xB40))++;
            p[0xB41] = st;
            {
                struct ActorControllerMotion *r = &actor->colliderGroup.motion;
                u32 one = 1;
                r->flags |= one;
            }
            Sound_PlaySongChecked(0xC1);
            break;
        case 1:
            if (actor->animationComplete != 0) {
                Armor_SetAnimationFromStart(actor,
                                            &gActorControllerBreakApartFollowAnimations[((actor->heading + 0x60) >> 6) & 3]);
                {
                    u32 next = *(p + 0xB40) + 1;
                    u32 zero = 0;
                    *(p + 0xB40) = next;
                    p[0xB41] = zero;
                    actor->actionCounter = zero;
                }
                ActorPalette_BeginTransition(p);
            }
            break;
        case 2: {
            u8 zero;
            struct ContactCollider *c;
            if (*(p + 0xB42) <= 0x1D)
                break;
            {
                u32 v = *((u16 *)(p + 0xB32));
                u32 m = 0x80;
                zero = 0;
                m |= v;
                *((u16 *)(p + 0xB32)) = m;
            }
            ActorPalette_Reset(p);
            *(u32 *)(p + 0xBC) |= 1;
            Anim_UnlinkFromList(p + 0xB4, 0);
            ScaledShadow_Disable(p + 0x114);
            Armor_SpawnDirectionalParticleFan(p);
            Armor_SpawnDirectionalParticleFan(p);
            Armor_SpawnDirectionalParticleFan(p);
            ActorMarker_InitMovingSprite(p);
            SceneCombatActor_SpawnBouncingEffect(p);
            ActorMarker_LaunchFragments(p, 1);
            SpriteColliderGroup_ResetActiveParts(p + 0xB58);
            (*(p + 0xB40))++;
            *(p + 0xB42) = zero;
            SetLayers(p);
            actor->shakeStrength = 0x14;
            *(u16 *)(p + 0x196) &= ~4;
            {
                struct ContactCollider *c2 = (struct ContactCollider *)(p + 0x190);
                u32 m = 0x40000;
                c2->reactionFlags |= m;
                c = c2;
            }
            Collider_SetAttackPowerAndForce(c, (u16)FixToInt(*(s16 *)(p + 0xB26) << 12), 100);
            c = (struct ContactCollider *)(p + 0x190);
            c->bounds = gActorControllerBreakApartColliderBounds;
            c->offset = gActorControllerBreakApartColliderOffset;
            p[0x1D2] = Math_Atan2(gGameState->positionX - *(s16 *)(p + 0x48),
                                  gGameState->positionZ - *(s16 *)(p + 0x4C));
        }
        case 3:
            if ((*(p + 0xB42) & 3) == 0) {
                Armor_SpawnRandomDirectionalParticle(p);
                Sound_PlaySongChecked(0x16E);
            }
            if (*(p + 0xB42) > 0x1D) {
                {
                    u16 four;
                    p[0xB40] = 0xFF;
                    p[0xB41] = 1;
                    {
                        u16 v = *(u16 *)(p + 0x1EA);
                        four = 4;
                        *(u16 *)(p + 0x1EA) = v | four;
                    }
                    *(u16 *)(p + 0x196) |= four;
                }
            }
            break;
    }
    if (*(p + 0xB44) != 0) {
        Camera_RequestShake(0x80);
        (*(p + 0xB44))--;
    }
}
