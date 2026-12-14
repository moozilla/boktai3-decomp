#include "monsters/armor/scene_combat_colliders.h"
static const struct ArmorAnimationRequest sActorControllerLayeredMidRestoreAnimations[4] = {
    {0x1A}, {0x1F}, {0x1F, 1}, {0x1A, 1}};

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_StartPaletteRestoreDelay(void *);
void ActorController_UpdateLayeredMidWithRestoreDelay(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &sActorControllerLayeredMidRestoreAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->anim.durationScale = 0x10;
            actor->actionPhase++;
            actor->actionReady = 0;
            actor->flags |= ARMOR_FLAG_GUARDING;
            SceneCombatActor_SelectFirstColliderNoStrafe(actor);
            Armor_StartPaletteRestoreDelay(actor);
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = ARMOR_PHASE_DONE;
                actor->actionReady = 1;
            }
            break;
    }
}
