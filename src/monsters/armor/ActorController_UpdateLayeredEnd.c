#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerLayeredEndAnimations[4] = {
    {0x1D, 0, 1}, {0x22, 0, 1}, {0x22, 1, 1}, {0x1D, 1, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void ActorController_UpdateLayeredEnd(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    if (*s == 0) {
        Armor_SetAnimationFromStart(
            actor, &sActorControllerLayeredEndAnimations[((actor->heading + 0x60) >> 6) & 3]);
        *s = 0xff;
        actor->actionReady = 1;
        actor->flags |= ARMOR_FLAG_GUARDING;
        SceneCombatActor_SelectFirstCollider(actor);
        *(u16 *)(s - 14) &= ~0x20;
    }
}
