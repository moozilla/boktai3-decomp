// Names describe observed behavior; the action interpretation is tentative.
#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerStopAnimations[4] = {
    {0x23, 0, 2}, {0x23, 0, 2}, {0x23, 1, 2}, {0x23, 1, 2}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void ActorPalette_DisableCallbacks(u8 *);

void ActorController_CompleteMotionTransition(struct SceneCombatActor *actor)
{
    if (actor->actionPhase == 0) {
        Armor_SetAnimationFromStart(
            actor, &sActorControllerStopAnimations[((actor->heading + 0x60) >> 6) & 3]);
        actor->actionPhase = 255;
        actor->actionReady = 1;
        SceneCombatActor_SelectFirstCollider(actor);
        actor->flags &= ~0x20;

        switch (actor->kind) {
            case 3:
            case 5:
            case 7:
            case 9:
            case 13:
            case 15:
                ActorPalette_DisableCallbacks((void *)actor);
                break;
        }
    }
}
