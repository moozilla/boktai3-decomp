#include "player/player.h"

s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimationIndex(struct Player *, s32, s32);
void Player_UpdateFacingFromInputHistory(struct Player *p);
void Player_InitTetherRecallContact(struct Player *p);
s32 Player_UpdateTetherRecallContact(struct Player *p);
void Player_SetState(struct Player *, s32, s32);

void Player_UpdateTetherRecall(struct Player *p)
{
    switch (p->statePhase) {
        case 0:
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x20),
                                         0x40)) {
                if (p->inputKeys->held & B_BUTTON) {
                    Player_SetState(p, 3, 1);
                } else {
                    Player_InitTetherRecallContact(p);
                    Player_SetState(p, 3, 4);
                }
            }
            break;
        case 1:
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x21), 0x40);
            if (!(p->inputKeys->held & B_BUTTON)) {
                Player_InitTetherRecallContact(p);
                Player_SetState(p, 3, 4);
            } else {
                p->stateFrame++;
            }
            break;
        case 4:
            p->cameraInputProcessed = 0;
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x22), 0x40);
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (Player_UpdateTetherRecallContact(p))
                Player_SetState(p, 3, 5);
            break;
        case 5:
            p->cameraInputProcessed = 0;
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x21), 0x40);
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (p->statModifierContext.bufferedAttack) {
                p->statModifierContext.bufferedAttack = 0;
                p->statePhase = 1;
            } else {
                p->stateFrame++;
                if (p->stateFrame > 9) {
                    p->statModifierContext.bufferedAttack = 0;
                    Player_SetState(p, 3, 6);
                }
            }
            break;
        case 6:
            p->cameraInputProcessed = 0;
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x20), 0x40);
            p->stateFrame++;
            if (p->stateFrame > 4)
                Player_SetState(p, 0, 0);
            break;
    }
}
