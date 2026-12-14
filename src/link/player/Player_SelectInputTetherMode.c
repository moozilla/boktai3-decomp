#include "global.h"
#include "player/player.h"
// Chooses the next tether mode from input (idle or move or open a nearby trigger) unless a locked mode is active
struct TriggerOpener;
s32 Trigger_TryOpenNearby(struct TriggerOpener *);
u32 Player_GetTetherMode(struct Player *);
s32 Player_SelectInputTetherMode(struct Player *p)
{
    s32 mode = p->state;
    if (p->inputKeys->pressed & L_BUTTON)
        mode = Player_GetTetherMode(p);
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
