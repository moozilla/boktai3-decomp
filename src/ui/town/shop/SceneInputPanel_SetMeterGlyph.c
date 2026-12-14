#include "ui/widgets/scene_input_panel.h"
#include "ui/hud/scene_hud_map.h"
static const u16 sSceneInputPanelMeterGlyphs[] = {0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F};
void SceneInputPanel_SetMeterGlyph(struct SceneInputPanel *panel, s32 value, s32 kind)
{
    panel->sprites[SCENE_PANEL_METER_MARK].position.x =
        ((gSceneHudMeterStartByCount[kind - 1] + value) << 3) + 8;
    AnimSprite_SelectGlyph(&panel->sprites[SCENE_PANEL_METER_LABEL], &panel->widgetResource,
                           sSceneInputPanelMeterGlyphs[value]);
}
