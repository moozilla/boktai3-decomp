#include "global.h"
#include "engine/input.h"
void HresvelgrDebug_NudgeScreenPositionWithB(u16 *p)
{
    if (gPadState[0] & 2) {
        if (gPadState[0] & 0x10)
            p[0] += 2;
        else if (gPadState[0] & 0x20)
            p[0] -= 2;
        if (gPadState[0] & 0x40)
            p[1] -= 2;
        else if (gPadState[0] & 0x80)
            p[1] += 2;
    }
}
