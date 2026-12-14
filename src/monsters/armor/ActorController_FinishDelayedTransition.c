#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerDelayedTransitionAnimations[4] = {
    {0xA, 0, 1}, {0xB, 0, 1}, {0xB, 1, 1}, {0xA, 1, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);

void ActorController_FinishDelayedTransition(struct SceneCombatActor *actor)
{
    if (actor->actionPhase == 0) {
        Armor_SetAnimationFromStart(
            actor,
            &sActorControllerDelayedTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
        actor->actionPhase = ARMOR_PHASE_DONE;
        actor->actionReady = 1;
        actor->anim.durationScale = 0x5B;
        SceneCombatActor_SelectFirstCollider(actor);
        actor->flags &= ~ARMOR_FLAG_MOVING;
    }
}
