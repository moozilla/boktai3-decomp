#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"
#include "player/player.h"

static const int sSlidingDoorsBlockedFacings[4][3] = {{0, 6, 7}, {0, 1, 2}, {2, 3, 4}, {4, 5, 6}};

int SlidingDoors_CheckActorCompatibility(struct SceneObjPool *pool, struct SceneObjSlot *slot)
{
    int i = 0;
    int actor = gPlayers[0]->facing;
    for (; i < 3; i++) {
        if (actor == sSlidingDoorsBlockedFacings[slot->dir][i])
            return 0;
    }
    return 1;
}
