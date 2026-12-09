#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerLayeredMidNoSoundAnimations[4] = {
    {0x1C}, {0x21}, {0x21, 1}, {0x1C, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void ActorController_UpdateLayeredMidNoSound(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    u8 st = *s;
    switch (st) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerLayeredMidNoSoundAnimations[((actor->heading + 0x60) >> 6) & 3]);
            (*s)++;
            actor->actionReady = st;
            {
                u16 *flags = (u16 *)(((void *)actor) + 0xb32);
                u32 updated = (*flags) | 2;
                *flags = updated;
            }
            SceneCombatActor_SelectFirstCollider(actor);
            *(u16 *)(s - 14) &= ~0x20;
            break;
        case 1:
            if (actor->animationComplete) {
                *s = 0xff;
                actor->actionReady = st;
                *(u16 *)(s - 14) &= ~2;
            }
            break;
    }
}
