#include "global.h"
#include "player/player.h"

void LinkPlayer_InitEnergy(struct Player *p)
{
    p->energy = p->maxEnergy = p->derivedStats[1] * 5 + 100;
}
