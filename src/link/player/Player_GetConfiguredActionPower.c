#include "global.h"
#include "player/player.h"
u32 Player_GetConfiguredActionBasePower(struct Player *);
u32 Player_GetConfiguredActionPower(struct Player *p)
{
    return Player_GetConfiguredActionBasePower(p);
}
