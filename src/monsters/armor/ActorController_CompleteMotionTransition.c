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
        actor->actionPhase = ARMOR_PHASE_DONE;
        actor->actionReady = 1;
        SceneCombatActor_SelectFirstCollider(actor);
        actor->flags &= ~ARMOR_FLAG_MOVING;

        switch (actor->kind) {
            case ARMOR_KIND_EARTH_PLUS:
            case ARMOR_KIND_CLOUD_PLUS:
            case ARMOR_KIND_FLAME_PLUS:
            case ARMOR_KIND_FROST_PLUS:
            case ARMOR_KIND_DUAL_PLUS:
            case ARMOR_KIND_DUAL_PLUS_REVERSED:
                ActorPalette_DisableCallbacks((void *)actor);
                break;
        }
    }
}
