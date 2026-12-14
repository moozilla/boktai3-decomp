#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"
void Player_AddControlFlags(struct Player *, u32);
void Player_UpdateFallPose(struct Player *p)
{
    if (p->movementRequestAnimated != 0)
        Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SHADOW | PLAYER_CONTROL_SUSPEND_COLLIDER |
                                      PLAYER_CONTROL_IGNORE_TERRAIN);
    else
        Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_HIDE_SHADOW |
                                      PLAYER_CONTROL_SUSPEND_COLLIDER |
                                      PLAYER_CONTROL_IGNORE_TERRAIN);
    Player_SetStatusBits(&p->statusFlags, 0x1100);
}
