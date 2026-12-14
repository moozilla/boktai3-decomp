#include "global.h"
#include "player/player.h"

void Player_AddControlFlags(struct Player *, u32);

void Player_UpdateResetBlink(struct Player *p)
{
    s32 value;
    struct Player *q;
    value = p->positionResetValue;
    if (value > 0) {
        Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
        if (p->directionFrame == 0 && p->tetherMode != 0x1D && p->tetherMode != 0x1E) {
            q = p;
            value--;
            if (value != 0 && ((value >> 2) & 1) != 0)
                Player_AddControlFlags(q, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_HIDE_SHADOW);
            q->positionResetValue = value;
        }
    }
}
