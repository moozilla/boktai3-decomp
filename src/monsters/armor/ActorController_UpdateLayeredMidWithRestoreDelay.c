#include "monsters/armor/scene_combat_colliders.h"
extern const u32 ActorController_LayeredMidRestoreAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_StartPaletteRestoreDelay(void *);
void ActorController_UpdateLayeredMidWithRestoreDelay(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &ActorController_LayeredMidRestoreAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->animationDuration = 0x10;
            actor->actionPhase++;
            actor->actionReady = 0;
            actor->flags |= SCENE_COMBAT_ACTOR_GUARDING;
            SceneCombatActor_SelectFirstColliderNoStrafe(actor);
            Armor_StartPaletteRestoreDelay(actor);
            break;
        case 1:
            if (actor->animationComplete) {
                actor->actionPhase = 0xff;
                actor->actionReady = 1;
            }
            break;
    }
}
