#include "ui/widgets/scene_input_navigation.h"
u32 SceneInput_GetNavigationKeys(struct SceneInputGridView *grid)
{
    u32 pressed = gPadState[0].pressed & DPAD_ANY;
    if (pressed) {
        grid->repeat = 0;
        return gPadState[0].pressed;
    } else {
        u32 held = gPadState[0].held & DPAD_ANY;
        if (held) {
            grid->repeat++;
            if (grid->repeat > 9) {
                grid->repeat = 0;
                return gPadState[0].held;
            }
        } else {
            grid->repeat = 0;
        }
        return 0;
    }
}
