#include "ui/widgets/scene_input_panel.h"
#include "engine/video/render.h"
void SceneInputPanel_HighlightCompare(struct SceneInputPanel *panel, u16 *palette)
{
    u16 *normal = (u16 *)(gPaletteBankData + 0x7540);
    panel->sprites[SCENE_PANEL_CURSOR].palette = palette;
    panel->sprites[SCENE_PANEL_CURSOR].paletteBank = 0x8000;
    panel->sprites[SCENE_PANEL_MODE_CURSOR].palette = normal;
    panel->sprites[SCENE_PANEL_MODE_CURSOR].paletteBank = 0x3AA;
    panel->sprites[SCENE_PANEL_PROMPT].palette = normal;
    panel->sprites[SCENE_PANEL_PROMPT].paletteBank = 0x3AA;
}
