#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_CanStartAttack(struct Sabata *volume)
{
    if (!(volume->lastStep == 2 || volume->lastStep == 10))
        return 0;
    if (volume->stepOutcome != 4)
        return 0;
    if (!(volume->proximityRewardFlags & 7))
        return 0;
    if (volume->base.players[0]->actionMode)
        return 0;
    if (volume->impactCount)
        return 0;
    return 1;
}
