#include "global.h"
#include "player/player.h"
// quantizes an angle to a quadrant and stores heading (0-1) and side flag

void Player_SetHeadingFromAngle(struct Player *p, s32 angle)
{
    u32 heading = ((angle + 0x60) & 0xff) >> 6;

    heading = (heading + 2) & 3;

    if (heading > 1) {
        p->heading = 3 - heading;
        p->side = 1;
    } else {
        p->heading = heading;
        p->side = 0;
    }
}
