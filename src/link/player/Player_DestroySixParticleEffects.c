#include "global.h"
#include "player/player.h"

void Effect_Remove(void *);
void Player_DestroySixParticleEffects(struct Player *p)
{
    s32 i;

    for (i = 0; i < 6; i++)
        Effect_Remove(&p->particleSlots[i]);
}
