#include "global.h"
#include "player/player.h"

void LinkPlayer_InitHealth(struct Player *p)
{
    p->life = p->maxLife = p->derivedStats[0] * 10;
}
