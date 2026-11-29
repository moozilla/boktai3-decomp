#define gActorBounceAnimations gUnk_0824EE30
#include "monsters/armor/scene_combat_actor.h"
extern const u32 gActorBounceAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void SceneCombatActor_SpawnBouncingParticle(void *);
void ActorController_UpdateBounceParticle(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0: {
            u32 four;
            Armor_SetAnimationFromStart(
                actor, &gActorBounceAnimations[((actor->heading + 0x60) >> 6) & 3]);
            four = 0xb32;
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SpawnBouncingParticle(actor);
            *(u16 *)(((void *)actor) + four) &= ~1;
            four = 4;
            ((struct ContactCollider *)(((void *)actor) + 0x238))->flags &= ~four;
            ((struct ContactCollider *)(((void *)actor) + 0x1e4))->flags &= ~four;
            ((struct ContactCollider *)(((void *)actor) + 0x28c))->flags &= ~four;
            ((struct ContactCollider *)(((void *)actor) + 0x190))->flags |= four;
            {
                struct ActorControllerMotion *render = (void *)(((void *)actor) + 0x180);
                u32 one = 1;
                render->flags &= ~one;
            }
            *(u16 *)(((void *)actor) + 0xb32) &= ~(long long)0x20;
            break;
        }
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}
