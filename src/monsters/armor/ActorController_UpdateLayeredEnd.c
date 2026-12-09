#include "monsters/armor/scene_combat_colliders.h"
extern const u32 gActorControllerLayeredEndAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void ActorController_UpdateLayeredEnd(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    if (*s == 0) {
        Armor_SetAnimationFromStart(
            actor, &gActorControllerLayeredEndAnimations[((actor->heading + 0x60) >> 6) & 3]);
        *s = 0xff;
        actor->actionReady = 1;
        actor->flags |= 2;
        SceneCombatActor_SelectFirstCollider(actor);
        *(u16 *)(s - 14) &= ~0x20;
    }
}
