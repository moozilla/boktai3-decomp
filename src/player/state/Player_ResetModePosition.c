#include "global.h"
#include "player/player.h"
void Player_SetActionPhase(struct Player *, u8);
s32 Player_ResetModePosition(struct Player *p, const struct ContactPosition *position, s32 value)
{
    if (p->kind == PLAYER_KIND_CONTROLLED && p->state == 0x1A) {
        p->body.position = *position;
        Player_SetActionPhase(p, 2);
        p->positionResetValue = value;
        p->positionResetTimer = 0;
        p->positionResetCounter = 0;
        p->positionResetState = 0;
        return 0;
    }
    return -1;
}
