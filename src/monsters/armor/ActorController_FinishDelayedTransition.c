#include "monsters/armor/scene_combat_colliders.h"

extern u32 ActorController_DelayedTransitionAnimations[];

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);

void ActorController_FinishDelayedTransition(struct SceneCombatActor *actor)
{
    if (actor->actionPhase == 0) {
        Armor_SetAnimationFromStart(
            actor,
            &ActorController_DelayedTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
        actor->actionPhase = 0xFF;
        actor->actionReady = 1;
        actor->animationDuration = 0x5B;
        SceneCombatActor_SelectFirstCollider(actor);
        actor->flags &= ~0x20;
    }
}
