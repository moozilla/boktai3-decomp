#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"
#include "player/player.h"

extern int gSlidingDoorsBlockedFacings[4][3];

int SlidingDoors_CheckActorCompatibility(struct SceneObjPool *pool, struct SceneObjSlot *slot)
{
    int i = 0;
    int actor = gPlayers[0]->facing;
    for (; i < 3; i++) {
        if (actor == gSlidingDoorsBlockedFacings[slot->dir][i])
            return 0;
    }
    return 1;
}
