#include "global.h"
#include "player/player.h"
// Chooses the next tether mode from input (idle or move or open a nearby trigger) unless a locked mode is active
struct TriggerOpener;
s32 Trigger_TryOpenNearby(struct TriggerOpener *);
u32 Player_GetTetherMode(struct Player *);
s32 Player_SelectInputTetherMode(struct Player *p)
{
    s32 mode = p->tetherMode;
    if (p->inputKeys->pressed & 0x200)
        mode = Player_GetTetherMode(p);
    if (p->directionFrame != 0)
        mode = 0x1D;
    else if (mode != 0x1D && mode != 0x17 && mode != 0x16 && mode != 0x1C && mode != 4 &&
             mode != 0xE) {
        if (p->inputKeys->pressed & 1) {
            if ((u8)Trigger_TryOpenNearby((struct TriggerOpener *)&p->positionalEffectGroup))
                mode = 0;
            else
                mode = 4;
        } else if ((s16)p->directionHistory[0] == -1 || (p->inputKeys->held & 0x100))
            mode = 0;
        else
            mode = 1;
    }
    return mode;
}
