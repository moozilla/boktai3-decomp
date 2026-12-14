#include "ui/town/shop_control.h"
void Shop_UpdateModePrompt(struct Shop *panel, s32 mode)
{
    switch (mode) {
        case 1:
            SceneInputPanel_PositionModeCursor(&panel->display, panel->mode);
            Shop_UpdateActionPrompt(panel);
            break;
        case 2:
            SceneInputPanel_PositionModeCursor(&panel->display, panel->mode);
        case 0:
            SceneInput_SetGlyphPair(&panel->modeGlyphs, 0, -1);
            break;
        case 3:
            SceneInputPanel_PositionModeCursor(&panel->display, panel->mode);
            SceneInput_SetGlyphPair(&panel->modeGlyphs, -1, -1);
            break;
    }
}
