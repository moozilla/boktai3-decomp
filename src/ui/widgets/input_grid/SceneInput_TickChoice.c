#include "gba/io_reg.h"
#include "ui/widgets/scene_input.h"
#include "engine/video/palette_pulse.h"
s32 SceneInput_TickChoice(struct AnimSprite *animSprite, void *resource, u8 *selection, u8 *blink)
{
    u32 change;
    if (gPadState[0].pressed & A_BUTTON) {
        animSprite->flags |= 1;
        return *selection;
    }
    if (gPadState[0].pressed & B_BUTTON) {
        animSprite->flags |= 1;
        return 0;
    }
    change = 0;
    if (*selection) {
        if (gPadState[0].pressed & DPAD_RIGHT)
            change = 1;
    } else {
        if (gPadState[0].pressed & DPAD_LEFT)
            change = 1;
    }
    if (change) {
        Sound_PlaySong(0xDC);
        *selection = 1 - *selection;
        if (*selection)
            AnimSprite_SelectGlyph(animSprite, resource, 0x4B);
        else
            AnimSprite_SelectGlyph(animSprite, resource, 0x4C);
    }
    if (blink)
        Palette_UpdateHighlightPulse(animSprite->palette + 12, blink);
    return -1;
}
