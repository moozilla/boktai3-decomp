#include "global.h"
#include "ui/pause/scene_hud_display.h"

static inline void hide(struct AnimSprite *w)
{
    w->flags |= 1;
}

/* HUD interpretation and descriptive names are tentative. */
void Hud_SetElementGroupFlags(struct SceneHudState *hud)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        /* row advances one sprite per slot: row->secondaryWidgets[0] is secondaryWidgets[i] */
        struct SceneHudState *row =
            (struct SceneHudState *)((u8 *)hud + i * sizeof(struct AnimSprite));
        hide(&hud->primaryWidgets[i]);
        hide(row->secondaryWidgets);
        hide(row->tertiaryWidgets);
    }
    for (i = 0; i < 3; i++) {
        struct SceneHudState *row =
            (struct SceneHudState *)((u8 *)hud + i * sizeof(struct AnimSprite));
        hide(&hud->extraWidgetsA[i]);
        hide(row->extraWidgetsB);
        hide(row->extraWidgetsC);
    }
}
