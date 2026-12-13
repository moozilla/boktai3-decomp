#include "monsters/armor/actor_controller.h"

void Armor_SetPlanarVelocity(struct SceneCombatActor *actor, s32 angle, s32 speed)
{
    actor->flags |= 0x40;
    actor->recoil.x = ActorController_TruncateMotion(gSineTable[(angle + 64) & 255] * speed);
    actor->recoil.z = ActorController_TruncateMotion(gSineTable[angle & 255] * speed);
}
