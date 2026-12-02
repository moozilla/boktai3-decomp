#include "objects/scene_object_slot.h"

void Camera_RequestShake(int);

void SlidingDoors_UpdateLowered(struct SceneObjSlot *slot)
{
    if (slot->timer) {
        Camera_RequestShake(slot->timer);
        slot->timer--;
    } else if (slot->loweredScript) {
        Script_Call(slot->loweredScript, NULL);
        slot->loweredScript = 0;
    }
}
