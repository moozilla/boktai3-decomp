#include "global.h"
#include "player/player.h"

s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimationIndex(struct Player *, s32, s32);
void Player_SetState(struct Player *, s32, s32);
void Player_SaveActionIndex(struct Player *);
s32 Player_UpdateFacingFromInputHistory(struct Player *);
void Player_BeginSlashAction(struct Player *);
s32 Player_UpdateSpinAction(struct Player *);
void Player_StartFacingDirectionalEffect(struct Player *, u32, void *, u32);

void Player_UpdateSlashAction(struct Player *p)
{
    s32 speed = 0x40;
    switch (p->statePhase) {
        case 0:
            Player_SaveActionIndex(p);
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x18), speed))
                Player_SetState(p, 3, 1);
            break;
        case 1:
            Player_SaveActionIndex(p);
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x19), 0x40);
            if (p->stateFrame > 6 && !(p->inputKeys->held & B_BUTTON)) {
                Player_BeginSlashAction(p);
                Player_SetState(p, 3, 4);
            } else
                p->stateFrame++;
            break;
        case 4:
            p->cameraInputProcessed = 0;
            Player_SetAnimationIndex(
                p,
                ActorVariant_GetTableValue(p->actionMode, p->statModifierContext.attackAnimation),
                speed);
            if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
                if (p->statModifierContext.attackAnimation == 0x1C) {
                    if (p->animation.frameIndex == 1 && p->animation.elapsed == 0)
                        Player_StartFacingDirectionalEffect(p, p->facing, &p->body.position, 0);
                } else if (p->statModifierContext.attackAnimation == 0x1B) {
                    if (p->animation.frameIndex == 1 && p->animation.elapsed == 0)
                        Player_StartFacingDirectionalEffect(p, p->facing, &p->body.position, 1);
                } else if (p->statModifierContext.attackAnimation == 0x1A) {
                    if (p->animation.frameIndex == 0 && p->animation.elapsed == 1)
                        Player_StartFacingDirectionalEffect(p, p->facing, &p->body.position, 2);
                }
            }
            if (Player_UpdateSpinAction(p))
                Player_SetState(p, 3, 5);
            break;
        case 5:
            p->cameraInputProcessed = 0;
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x18), speed))
                Player_SetState(p, 3, 6);
            break;
        case 6:
            p->cameraInputProcessed = 0;
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (p->statModifierContext.bufferedAttack) {
                p->statModifierContext.bufferedAttack = 0;
                p->statePhase = 0;
            } else if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x19),
                                                speed)) {
                p->statModifierContext.bufferedAttack = 0;
                Player_SetState(p, 0, 0);
            }
            break;
    }
}
