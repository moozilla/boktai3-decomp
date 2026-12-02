#include "player/player.h"

s32 Player_SelectHistoryDirection(struct Player *player)
{
    s32 direction = (s16)player->directionHistory[1];
    s32 next, previous, i;

    if (direction == -1)
        return player->facing;
    if (direction & 1)
        return direction;

    next = (direction + 1) & 7;
    previous = (direction + 7) & 7;
    for (i = 2; i <= 9; i++) {
        s16 sample = player->directionHistory[i];
        if (sample != -1) {
            if (sample == next || sample == previous)
                return sample;
            if (sample != direction)
                return direction;
        }
    }
    return player->facing;
}