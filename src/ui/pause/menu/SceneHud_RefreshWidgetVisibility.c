#include "global.h"
#include "ui/pause/scene_hud_display.h"

static inline void show(struct AnimSprite *w)
{
    w->flags &= ~1;
}
static inline void hide(struct AnimSprite *w)
{
    w->flags |= 1;
}

s32 PauseMenu_IsEquipmentSelectionEnabled(struct SceneHudState *);
u32 PauseMenu_GetSelectedListEntryType(struct SceneHudState *);

void SceneHud_RefreshWidgetVisibility(struct SceneHudState *p)
{
    s32 blocked = 0;
    s32 i;
    if (PauseMenu_IsEquipmentSelectionEnabled(p) == 1)
        blocked = 1;
    for (i = 0; i < 3; i++) {
        if (i == 0 && p->primaryVisible)
            show(p->primaryWidgets);
        else
            hide(&p->primaryWidgets[i]);
        if (i == 0 && p->secondaryCount && !blocked)
            show(p->secondaryWidgets);
        else
            hide(&p->secondaryWidgets[i]);
        if (PauseMenu_GetSelectedListEntryType(p) && i == 0 && p->tertiaryVisible && !blocked)
            show(p->tertiaryWidgets);
        else
            hide(&p->tertiaryWidgets[i]);
    }
    for (i = 0; i < 3; i++) {
        /* row advances one sprite per slot: row->extraWidgetsB[0] is extraWidgetsB[i] */
        struct SceneHudState *row =
            (struct SceneHudState *)((u8 *)p + i * sizeof(struct AnimSprite));
        hide(&p->extraWidgetsA[i]);
        hide(row->extraWidgetsB);
        hide(row->extraWidgetsC);
    }
}
