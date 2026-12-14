#include "global.h"
#include "player/player.h"

s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimationIndex(struct Player *, s32, s32);
void Player_SetState(struct Player *, s32, s32);
void Player_SaveActionIndex(struct Player *);
s32 Player_UpdateFacingFromInputHistory(struct Player *);
void Player_StartContactAttack(struct Player *);
s32 Player_UpdateSweepAction(struct Player *);
void Player_StartDirectionalEffect(struct Player *, u32, void *);

void Player_UpdateThrowAction(struct Player *p)
{
    switch (p->statePhase) {
        case 0:
            Player_SaveActionIndex(p);
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x15), 0x40))
                Player_SetState(p, 3, 1);
            break;
        case 1:
            Player_SaveActionIndex(p);
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x16), 0x40);
            if (!(p->inputKeys->held & B_BUTTON)) {
                Player_StartContactAttack(p);
                Player_SetState(p, 3, 4);
            } else
                p->stateFrame++;
            break;
        case 4:
            p->cameraInputProcessed = 0;
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x17), 0x40);
            if (p->actionMode == PLAYER_MODE_DARK_TRANCE && p->animation.frameIndex == 2 &&
                p->animation.elapsed == 0)
                Player_StartDirectionalEffect(p, p->facing, &p->body.position);
            if (Player_UpdateSweepAction(p))
                Player_SetState(p, 3, 6);
            break;
        case 6:
            p->cameraInputProcessed = 0;
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (p->statModifierContext.bufferedAttack) {
                p->statModifierContext.bufferedAttack = 0;
                p->statePhase = 0;
            } else {
                p->stateFrame++;
                if (p->stateFrame >= p->statModifierContext.windupFrames) {
                    p->statModifierContext.bufferedAttack = 0;
                    Player_SetState(p, 0, 0);
                }
            }
            break;
    }
}
