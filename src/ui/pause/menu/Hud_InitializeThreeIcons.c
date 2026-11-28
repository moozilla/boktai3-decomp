#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "ui/widgets/scene_input.h"
#include "ui/pause/scene_hud_display.h"

/* HUD interpretation and descriptive names are tentative. */
void Hud_InitializeThreeIcons(struct SceneHudState *hud)
{
    struct SceneInputPackedPosition offset;
    s32 i;
    offset.y = 8;
    offset.z = 0;
    for (i = 0; i < 3; i++) {
        offset.x = (i + 14) * 8;
        AnimSprite_InitLinked(&hud->countdownDigits[i], hud->widgetResource, 0x29, 0x10031, 0, 0,
                              60, &offset);
        hud->countdownDigits[i].paletteBank = 0;
        hud->countdownDigits[i].palette =
            (u16 *)(gPaletteBankData + (hud->countdownDigits[i].paletteBank << 5));
    }
}
