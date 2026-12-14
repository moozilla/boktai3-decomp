#include "global.h"
#include "player/player.h"

/* Tentative: position offset used as the player's action origin. */
void LinkPlayer_SetFacingActionOrigin(struct Player *p)
{
    p->actionOrigin = p->body.position;
    if (p->facing == 4) {
        p->actionOrigin.x -= 20;
        p->actionOrigin.y += 330;
        p->actionOrigin.z += 60;
    } else {
        p->actionOrigin.x += 20;
        p->actionOrigin.y += 330;
        p->actionOrigin.z -= 30;
    }
}
