#include "global.h"
#include "player/player.h"
/* Chooses the player's input-driven action mode for this update (tentative). */
u32 Player_GetTetherMode(struct Player *);
s32 Trigger_TryOpenNearby(void *);
void Player_StopLocalActionSounds(struct Player *);
void Player_ClearMovementLock(struct Player *);
s32 Player_TryStepForward(struct Player *);

static inline s32 IsScene5(struct Player *p)
{
    if (p->active != 0 && p->sceneMode == 5)
        return 1;
    return 0;
}

u32 Player_SelectInputMode(struct Player *p)
{
    u32 mode = p->state;
    if (p == NULL || !IsScene5(p)) {
        if (p->inputKeys->pressed & L_BUTTON)
            mode = Player_GetTetherMode(p);
    }
    if (p->directionFrame != 0) {
        u32 c = p->contactSpecial;
        mode = 0x1d;
        if (c != 0)
            mode = 0x1e;
        Player_StopLocalActionSounds(p);
        Player_ClearMovementLock(p);
        return mode;
    }
    if (mode - 0x1d > 1 && mode != 0x1b && mode != 0x1c && mode != 0x18 && mode != 0x17 &&
        mode != 0x16 && p->positionResetTimer != 0)
        mode = 0x15;
    switch (mode) {
        case 2:
        case 3:
        case 7:
        case 14:
        case 16:
        case 18:
        case 27:
        case 28:
        case 29:
        case 30:
            break;
        case 4:
            if (Player_TryStepForward(p) != 0)
                break;
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 12:
        case 13:
        case 15:
        case 17:
        case 21:
        case 22:
        case 23:
        case 24:
        case 37:
        zero:
            mode = 0;
            break;
        default:
            if (p && IsScene5(p)) {
                if ((s16)p->directionHistory[0] == -1 || p->inputKeys->held & R_BUTTON)
                    goto zero;
                mode = 1;
            } else {
                if (p->inputKeys->pressed & B_BUTTON) {
                    mode = 3;
                    break;
                }
                if (p->inputKeys->pressed & A_BUTTON) {
                    u8 opened = Trigger_TryOpenNearby(&p->body);
                    mode = 7;
                    if (!opened)
                        break;
                    goto zero;
                }
                if ((s16)p->directionHistory[0] == -1 || p->inputKeys->held & R_BUTTON)
                    goto zero;
                mode = 1;
            }
            break;
    }
    return mode;
}
