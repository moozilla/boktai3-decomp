#include "ui/widgets/scene_input_navigation.h"

u32 SceneInput_ReadRepeatingDirections(struct SceneInputGridView *s)
{
    if (gPadState[0].pressed & DPAD_ANY) {
        s->repeatTimer = 0;
        return gPadState[0].pressed;
    }
    if (gPadState[0].held & DPAD_ANY) {
        if (++s->repeatTimer > 9) {
            s->repeatTimer = 0;
            return gPadState[0].held;
        }
    } else {
        s->repeatTimer = 0;
    }
    return 0;
}
