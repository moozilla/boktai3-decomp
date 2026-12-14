#include "ui/town/shop_control.h"
void Shop_UpdateActionPrompt(struct Shop *panel)
{
    switch (panel->mode) {
        case 4:
        case 5: {
            s32 action = Shop_ClassifySelectedAction(panel);
            if (action) {
                switch (action) {
                    case 0:
                    default:
                        break;
                    case 1:
                        SceneInput_SetGlyphPair(&panel->modeGlyphs, 0, 7);
                        return;
                    case -1:
                        SceneInput_SetGlyphPair(&panel->modeGlyphs, 0, 6);
                        return;
                }
            }
            break;
        }
        case 2:
        default:
            break;
        case 1:
            SceneInput_SetGlyphPair(&panel->modeGlyphs, 0, 3);
            return;
    }
    SceneInput_SetGlyphPair(&panel->modeGlyphs, 0, -1);
}
