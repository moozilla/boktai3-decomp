#include "global.h"
#include "engine/input.h"
void Vanargand_NudgeScreenPositionWithB(u16 *p)
{
    if (gPadState[0].held & B_BUTTON) {
        if (gPadState[0].held & DPAD_RIGHT)
            p[0] += 2;
        else if (gPadState[0].held & DPAD_LEFT)
            p[0] -= 2;
        if (gPadState[0].held & DPAD_UP)
            p[1] -= 2;
        else if (gPadState[0].held & DPAD_DOWN)
            p[1] += 2;
    }
}
