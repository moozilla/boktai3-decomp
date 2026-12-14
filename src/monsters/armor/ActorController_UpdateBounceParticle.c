#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerBounceAnimations[4] = {
    {0x1B}, {0x20}, {0x20, 1}, {0x1B, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void SceneCombatActor_SpawnBouncingParticle(void *);
void ActorController_UpdateBounceParticle(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &sActorControllerBounceAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SpawnBouncingParticle(actor);
            actor->flags &= ~ARMOR_FLAG_ARMORED;
            SceneCombatActor_SelectFirstColliderNoStrafe(actor);
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = ARMOR_PHASE_DONE;
                actor->actionReady = 1;
            }
            break;
    }
}
