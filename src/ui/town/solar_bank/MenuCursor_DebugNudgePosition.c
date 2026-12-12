#include "global.h"
#include "engine/input.h"
#include "gba/io_reg.h"
// unreferenced helper that moves a two-value u16 cursor by one with the held d-pad; follows MenuCursor_Create (debug-style like HresvelgrDebug_Nudge*)

void MenuCursor_DebugNudgePosition(u16 *cursor)
{
    if (gPadState[0].held & DPAD_RIGHT)
        cursor[0]++;
    else if (gPadState[0].held & DPAD_LEFT)
        cursor[0]--;
    if (gPadState[0].held & DPAD_UP)
        cursor[1]--;
    else if (gPadState[0].held & DPAD_DOWN)
        cursor[1]++;
}
