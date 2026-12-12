#include "ui/widgets/hud_config_menu.h"

void TextWindow_SetBounds(u32, u32, u32, u32, u32);

void Hud_SetConfigFirstValueBounds(struct SceneHudState *menu)
{
    TextWindow_SetBounds(menu->settingsWindows[0][1], 14, 3, 15, 2);
}
