#include "monsters/armor/scene_combat_actor.h"

/* tentative: 4-state armor defeat sequence with particle bursts */

extern const u32 Armor_DefeatAnimations[];
void Sound_PlaySongChecked(u32);
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_SpawnRandomDirectionalParticle(u8 *);
void Armor_SpawnDirectionalParticleFan(u8 *);
void Anim_UnlinkFromList(void *, u32);
void ScaledShadow_Disable(void *);
void ActorMarker_InitMovingSprite(void *);
void SceneCombatActor_SpawnBouncingEffect(u8 *);
void ActorMarker_LaunchFragments(u8 *, u32);
void SpriteColliderGroup_ResetActiveParts(struct ArmorLaunchGroup *);
void ActorMarker_InitOffsetPosition(u8 *);
static inline void Armor_CheckFlagRefresh(u8 *q)
{
    if (*(u16 *)(q + 0xb32) & 1)
        ActorMarker_InitOffsetPosition(q);
}
void Armor_UpdateDefeatSequence(struct SceneCombatActor *actor)
{
    u8 *p = (void *)actor;
    u8 st = *(p + 0xb40);
    switch (st) {
        case 0: {
            u32 one;
            Armor_SetAnimationFromStart(actor, &Armor_DefeatAnimations[((actor->heading + 0x60) >> 6) & 3]);
            (*(p + 0xb40))++;
            actor->actionReady = st;
            ((struct ContactCollider *)(p + 0x238))->flags |= 4;
            ((struct ContactCollider *)(p + 0x1e4))->flags |= 4;
            ((struct ContactCollider *)(p + 0x28c))->flags |= 4;
            ((struct ContactCollider *)(p + 0x190))->flags |= 4;
            {
                struct ActorControllerMotion *render = &actor->colliderGroup.motion;
                one = 1;
                render->flags |= one;
            }
            actor->flags &= ~0x20;
            Armor_CheckFlagRefresh(p);
        }
        case 1:
            if (!(p[0xb42] & 7))
                Armor_SpawnRandomDirectionalParticle(p);
            if (p[0xb42] > 14)
                p[0xb40]++;
            break;
        case 2:
            *(u32 *)(p + 0xbc) |= 1;
            Anim_UnlinkFromList(p + 0xb4, 0);
            ScaledShadow_Disable(p + 0x114);
            Armor_SpawnDirectionalParticleFan(p);
            Armor_SpawnDirectionalParticleFan(p);
            Armor_SpawnDirectionalParticleFan(p);
            ActorMarker_InitMovingSprite(p);
            SceneCombatActor_SpawnBouncingEffect(p);
            ActorMarker_LaunchFragments(p, 0);
            SpriteColliderGroup_ResetActiveParts(&actor->parts);
            {
                u8 v = *(p + 0xb40) + 1;
                u8 zero = 0;
                *(p + 0xb40) = v;
                p[0xb42] = zero;
            }
        case 3:
            if (!(p[0xb42] & 3)) {
                Armor_SpawnRandomDirectionalParticle(p);
                Sound_PlaySongChecked(0x16e);
            }
            if (p[0xb42] > 0x1d)
                p[0xb40] = 0xff;
            break;
    }
}
