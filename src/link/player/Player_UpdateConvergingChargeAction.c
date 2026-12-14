#include "global.h"
#include "player/player_status_flags.h"

s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimationIndex(struct Player *, s32, s32);
void Player_SetState(struct Player *, s32, s32);
s32 Player_IsUnflaggedBelowResourceLimit(struct Player *);
void LinkPlayer_SetFacingActionOrigin(struct Player *);
void Player_PlayLocalSong(s32, u32);
void Player_StopLocalSong(s32, u32);
s32 Player_IsUnflaggedBelowResourceLimit(struct Player *);
void Player_EmitConvergingParticle(struct Player *, void *);

void Player_UpdateConvergingChargeAction(struct Player *p)
{
    if (p->state != 7) {
        Player_SetState(p, 7, 0);
    }
    switch (p->statePhase) {
        case 0:
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0), 0x40);
            Player_SetState(p, 7, 1);
            break;
        case 1:
            if (p->stateFrame == 0) {
                if ((u8)(p->facing - 2) <= 4) {
                    p->facing = 4;
                    p->heading = 1;
                    p->side = 0;
                } else {
                    p->facing = 0;
                    p->heading = 0;
                    p->side = 0;
                }
                LinkPlayer_SetFacingActionOrigin(p);
                p->stateFrame++;
            }
            p->effectOffsetZ = 15;
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 8), 0x40)) {
                Player_PlayLocalSong(p->slot, 0xCB);
                if (!(p->inputKeys->held & A_BUTTON)) {
                    Player_SetState(p, 7, 4);
                } else if (Player_IsUnflaggedBelowResourceLimit(p)) {
                    Player_PlayLocalSong(p->slot, 0x2E4);
                    p->chargeSoundActive = 1;
                    p->chargeCounter = 0;
                    Player_SetState(p, 7, 2);
                } else {
                    p->chargeCounter = 0;
                    Player_SetState(p, 7, 3);
                }
            }
            break;
        case 2:
            Player_AddStatusFlags(p, 0xA0);
            if (p->chargeCounter <= 4) {
                p->chargeCounter++;
                if (p->chargeCounter == 5)
                    Player_PlayLocalSong(p->slot, 0x239);
            }
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 9), 0x40);
            p->effectOffsetZ = 30;
            LinkPlayer_SetFacingActionOrigin(p);
            Player_EmitConvergingParticle(p, &p->actionOrigin);
            p->actionEighteenParameter = 0x16F;
            if (p->stateFrame <= 0x1F)
                p->actionEighteenDuration = p->stateFrame;
            else
                p->actionEighteenDuration = 0x40 - p->stateFrame;
            p->stateFrame++;
            if (p->stateFrame > 0x40)
                p->stateFrame = 0;
            if (!(p->inputKeys->held & A_BUTTON)) {
                Player_StopLocalSong(p->slot, 0x239);
                p->chargeSoundActive = 0;
                Player_SetState(p, 7, 4);
            } else if (!Player_IsUnflaggedBelowResourceLimit(p)) {
                Player_StopLocalSong(p->slot, 0x239);
                p->chargeSoundActive = 0;
                Player_SetState(p, 7, 3);
            }
            break;
        case 3:
            Player_AddStatusFlags(p, 0x80);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 10), 0x40);
            p->effectOffsetZ = 30;
            if (!(p->inputKeys->held & A_BUTTON)) {
                Player_SetState(p, 7, 4);
            } else if (Player_IsUnflaggedBelowResourceLimit(p)) {
                Player_PlayLocalSong(p->slot, 0x239);
                p->chargeSoundActive = 1;
                p->chargeCounter = 0;
                Player_SetState(p, 7, 2);
            }
            break;
        case 4:
            p->effectOffsetZ = 15;
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 11), 0x40)) {
                p->heading = p->facing;
                p->side = 0;
                Player_SetState(p, 0, 0);
            }
            break;
    }
}
