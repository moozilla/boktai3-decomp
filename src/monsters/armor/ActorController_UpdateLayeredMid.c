#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerLayeredMidAnimations[4] = {
    {0x19}, {0x1E}, {0x1E, 1}, {0x19, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Sound_PlaySongChecked(u32);
void ActorController_UpdateLayeredMid(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    u8 st = *s;
    switch (st) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sActorControllerLayeredMidAnimations[((actor->heading + 0x60) >> 6) & 3]);
            (*s)++;
            actor->actionReady = st;
            {
                u16 *flags = (u16 *)(((void *)actor) + 0xb32);
                u32 updated = (*flags) | 2;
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
