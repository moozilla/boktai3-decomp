#include "global.h"
#include "player/player.h"
// switch on tetherPhase: starts the tether animation and sequence then periodically adds control flags 5 and ends the sequence after 0x37 frames
void Sound_PlaySong(u32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
void ActorSequence_Begin(struct Player *, s32, s32);
void Player_AddControlFlags(struct Player *, u32);

void Player_UpdateTetherSequence(struct Player *p)
{
    switch (p->tetherPhase) {
        case 0:
            Sound_PlaySong(0x39e);
            Player_SetAnimation(p, 0xe9, 0x40, 1);
            ActorSequence_Begin(p, 0x24, 1);
            break;
        case 1:
            break;
        case 2:
            if ((p->tetherFrame & 7) >= 7 - (p->tetherFrame >> 3))
                Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_HIDE_SHADOW);
            if (++p->tetherFrame > 0x37)
                ActorSequence_Begin(p, 0x24, 3);
            break;
        case 3:
            Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_HIDE_SHADOW);
            break;
    }
}
