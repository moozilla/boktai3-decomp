#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

extern u32 gSlidingDoorsPoseBPriorities[8][3];

void SlidingDoors_UpdatePoseB(struct SceneObjSlot *slot)
{
    slot->sprite.priority = gSlidingDoorsPoseBPriorities[slot->dir][slot->pose];
    if (slot->dir <= 1 || slot->dir == 4 || slot->dir == 5) {
        slot->sprite.position = slot->q0.signedPosition;
    } else {
        slot->sprite.position.x = slot->q0.position.x + 40;
        slot->sprite.position.y = slot->q0.position.y + 90;
        slot->sprite.position.z = slot->q0.position.z + 40;
    }
}
