#include "scene/actor/modifier_list.h"

void ModifierMenu_ReleaseTextResources(struct ModifierMenu *);
void ModifierMenu_HideDisplayObjects(struct ModifierMenu *);

void ModifierMenu_ClearDisplay(struct ModifierMenu *menu)
{
    ModifierMenu_ReleaseTextResources(menu);
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    ModifierMenu_HideDisplayObjects(menu);
}
