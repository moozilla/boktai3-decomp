#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_TakeReachedTarget(struct Sabata *sabata)
{
    s32 result;
    if (sabata->targetReached != 1) {
        result = 0;
    } else {
        sabata->targetReached = 0;
        result = 1;
    }
    return result;
}
