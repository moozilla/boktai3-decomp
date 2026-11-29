#include "objects/solar_bomb.h"

s32 SolarBomb_OnTaskDestroy(struct SolarBomb *bomb)
{
    s32 i;
    Sprite_Remove(&bomb->sprite);
    for (i = 0; i < 8; i++)
        Effect_Remove(&bomb->particles[i]);
    return 0;
}
