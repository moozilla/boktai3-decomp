#include "global.h"
#include "player/player.h"
void Player_SetActionPhase(struct Player *, u8);
void Player_AdvanceTetherPhase(struct Player *p)
{
    if (p->state == 0x1F) {
        if (p->statePhase == 3)
            Player_SetActionPhase(p, 4);
    } else if (p->state == 0x20) {
        if (p->statePhase == 4)
            Player_SetActionPhase(p, 5);
    } else if (p->state == 0x24) {
        if (p->actionMode == PLAYER_MODE_SABATA) {
            if (p->statePhase == 3)
                Player_SetActionPhase(p, 4);
        } else {
            if (p->statePhase == 1)
                Player_SetActionPhase(p, 2);
        }
    } else if (p->kind == PLAYER_KIND_SCRIPTED && p->state == 0x15 && p->statePhase == 1) {
        Player_SetActionPhase(p, 4);
    }
}
