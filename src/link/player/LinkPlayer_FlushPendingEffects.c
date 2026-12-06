#include "global.h"
#include "player/player.h"

void LinkPlayer_EmitStatusParticles(struct Player *);

void LinkPlayer_FlushPendingEffects(struct Player *p)
{
    s32 i;
    s32 count = p->movementModifierActive;

    for (i = 0; i < count; i++)
        LinkPlayer_EmitStatusParticles(p);
}
