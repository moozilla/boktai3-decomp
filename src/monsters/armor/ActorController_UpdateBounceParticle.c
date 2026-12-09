#define gActorBounceAnimations gUnk_0824EE30
#include "monsters/armor/scene_combat_colliders.h"
extern const u32 gActorBounceAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void SceneCombatActor_SpawnBouncingParticle(void *);
void ActorController_UpdateBounceParticle(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &gActorBounceAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SpawnBouncingParticle(actor);
            actor->flags &= ~1;
            SceneCombatActor_SelectFirstColliderNoStrafe(actor);
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}
