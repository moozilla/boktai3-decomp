#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_TakeReachedTarget(struct Sabata *volume)
{
    s32 result;
    if (volume->targetReached != 1) {
        result = 0;
    } else {
        volume->targetReached = 0;
        result = 1;
    }
    return result;
}
