#include "global.h"
#include "ui/pause/scene_hud_display.h"

u8 PauseMenu_GetSelectedListEntryType(struct SceneHudState *p)
{
    return ((struct SceneHudSecondaryView *)p)->options[p->selection].enabled;
}
