#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

static const u32 sSlidingDoorsPoseCPriorities[4][3] = {{2, 2, 2}, {2, 2, 2}, {2, 2, 2}, {2, 2, 2}};

void SlidingDoors_UpdatePoseC(struct SceneObjSlot *slot)
{
    slot->sprite.priority = sSlidingDoorsPoseCPriorities[slot->dir][slot->pose];
    if (slot->pose == 2) {
        slot->sprite.position.x = slot->q0.position.x - 40;
        slot->sprite.position.y = slot->q0.position.y - 90;
        slot->sprite.position.z = slot->q0.position.z - 40;
    } else if (slot->pose == 0 && (slot->dir == 2 || slot->dir == 3)) {
        slot->sprite.position.x = slot->q0.position.x + 80;
        slot->sprite.position.y = slot->q0.position.y + 180;
        slot->sprite.position.z = slot->q0.position.z + 80;
    } else {
        slot->sprite.position = slot->q0.signedPosition;
    }
}
