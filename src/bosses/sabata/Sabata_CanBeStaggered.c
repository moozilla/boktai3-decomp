#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_CanBeStaggered(struct Sabata *sabata)
{
    if (!(sabata->lastStep == 2 || sabata->lastStep == 10))
        return 0;
    if (sabata->stepOutcome != 4)
        return 0;
    if (!(sabata->proximityRewardFlags & 7))
        return 0;
    if (sabata->base.players[0]->actionMode)
        return 0;
    if (sabata->impactCount)
        return 0;
    return 1;
}
