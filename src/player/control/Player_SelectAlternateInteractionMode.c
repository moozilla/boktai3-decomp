#include "global.h"
#include "player/player.h"
struct TriggerOpener;
s32 Trigger_TryOpenNearby(struct TriggerOpener *);
void Player_EnterState(struct Player *, s32, s32);
s32 Player_SelectAlternateInteractionMode(struct Player *p)
{
    s32 mode;
    if (p->state != 0x17 && p->controlSlot >= 0) {
        p->interactionResetCounter = 0;
        p->directionFrame = 0;
        p->terrainRecoveryCounter = 0;
        Player_EnterState(p, 0x17, 0);
    }
    mode = p->state;
    if (p->directionFrame != 0)
        mode = 0x1D;
    else if (mode != 0x1D && mode != 0x17 && mode != 0x16 && mode != 0x1C && mode != 4 &&
             mode != 0xE) {
        if (p->inputKeys->pressed & A_BUTTON) {
            if ((u8)Trigger_TryOpenNearby((struct TriggerOpener *)&p->body))
                mode = 0;
            else
                mode = 4;
        } else if ((s16)p->directionHistory[0] == -1 || (p->inputKeys->held & R_BUTTON))
            mode = 0;
        else
            mode = 1;
    }
    return mode;
}
