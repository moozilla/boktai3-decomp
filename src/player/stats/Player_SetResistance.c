#include "global.h"
#include "player/player.h"

void Player_SetResistance(struct Player *p, s32 i, u8 value)
{
    p->cueDefenses[i] = value;
}
