#include "ui/widgets/hud_config_menu.h"

void SelectionPanel_UpdateCursor(struct SceneHudState *menu, s32 visible)
{
    struct AnimSprite *cursor = &menu->categoryWidgets[5];
    struct AnimSprite *arrows = menu->settingsArrows;
    struct AnimSprite *values = menu->settingsValues;
    const u8 *settings = menu->savedSettings;

    if (!visible) {
        AnimSprite_Hide(cursor);
        AnimSprite_Hide(&arrows[0]);
        AnimSprite_Hide(&arrows[1]);
    } else {
        s32 row = menu->settingsRow;
        s32 y = row * 16 + 24;
        cursor->flags &= ~1;
        cursor->position.x = 0;
        cursor->position.y = y;
        AnimSprite_Show(&arrows[0]);
        AnimSprite_Show(&arrows[1]);
        /* The longest English option needs three extra tiles on the left. */
        arrows[0].position.x = row == 0 ? 104 : 128;
        arrows[1].position.x = 216;
        arrows[0].position.y = arrows[1].position.y = y;
    }
    Anim_LoadKeyframe(&values[0], menu->widgetResource, settings[0] + 0x4d, 1);
    Anim_LoadKeyframe(&values[1], menu->widgetResource, settings[1] + 0x4d, 1);
    Anim_LoadKeyframe(&values[2], menu->widgetResource, 0x4e - settings[2], 1);
}
