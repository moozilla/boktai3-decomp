#define gActorLayeredMidAnimations gUnk_0824EDD8
#include "monsters/armor/scene_combat_colliders.h"
extern const u32 gActorLayeredMidAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Sound_PlaySongChecked(u32);
void ActorController_UpdateLayeredMid(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    u8 st = *s;
    switch (st) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &gActorLayeredMidAnimations[((actor->heading + 0x60) >> 6) & 3]);
            (*s)++;
            actor->actionReady = st;
            {
                u16 *flags = (u16 *)(((void *)actor) + 0xb32);
                u32 current = *flags;
                u32 updated = 2;
                updated |= current;
                *flags = updated;
            }
            {
                u32 v = *(u16 *)(((void *)actor) + 0xb22);
                *(u16 *)(((void *)actor) + 0xb20) = v;
            }
            SceneCombatActor_SelectFirstCollider(actor);
            *(u16 *)(s - 14) &= ~0x20;
            Sound_PlaySongChecked(0xc2);
            break;
        case 1:
            if (actor->animationComplete) {
                *s = 0xff;
                actor->actionReady = st;
            }
            break;
    }
}
