#include "global.h"
#include "player/player.h"
#include "player/player_status_flags.h"

u32 Player_ConsumeStateEntry(struct Player *);
void Player_SetPendingCallback(struct Player *, void (*)(struct Player *));
void Player_OnFadeMotionExit(struct Player *);
void Player_AddControlFlags(struct Player *, s32);
void Player_SetActionPhase(struct Player *, u8);
void ActorSequence_Begin(struct Player *, s32, s32);
void Player_UpdateScaleTransition(struct Player *p)
{
    struct AnimSprite *sprite;
    if (Player_ConsumeStateEntry(p))
        Player_SetPendingCallback(p, Player_OnFadeMotionExit);
    sprite = &p->animation;
    sprite->flags |= 2;
    Player_AddStatusFlags(p, 0x40000);
    p->statusFlags |= 0x1100;
    Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SHADOW | PLAYER_CONTROL_SUSPEND_COLLIDER |
                                  PLAYER_CONTROL_IGNORE_TERRAIN);
    switch (p->tetherPhase) {
        case 0:
            if (p->tetherFrame <= 63) {
                sprite->scaleY = sprite->scaleX = 64 - p->tetherFrame;
                p->tetherFrame++;
            } else
                Player_SetActionPhase(p, 1);
            break;
        case 1:
            Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE);
            break;
        case 2:
            sprite->flags &= ~1;
            if (++p->tetherFrame < 64) {
                sprite->scaleY = sprite->scaleX = p->tetherFrame;
            } else {
                sprite->flags &= ~2;
                ActorSequence_Begin(p, 0, 0);
            }
            break;
    }
}
