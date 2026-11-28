#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_LoadEquipmentIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
void PauseMenu_LoadCategoryIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
void PauseMenu_LoadIndexedIconKeyframe(struct SceneHudState *, struct AnimSprite *, s32);
s32 PauseMenu_IsEquipmentSelectionEnabled(struct SceneHudState *);
s32 PauseMenu_GetSelectedListEntryType(struct SceneHudState *);

static inline void show(struct AnimSprite *w)
{
    w->flags &= ~1;
}
static inline void hide(struct AnimSprite *w)
{
    w->flags |= 1;
}

void SceneHud_RefreshSecondaryOptions(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        s32 index = i + p->selection;
        if (index >= p->secondaryCount)
            index -= p->secondaryCount;
        if (((struct SceneHudSecondaryView *)p)->options[index].enabled)
            PauseMenu_LoadEquipmentIconFrame(
                p, &p->secondaryWidgets[i],
                ((struct SceneHudSecondaryView *)p)->options[index].icon);
        else
            PauseMenu_LoadCategoryIconFrame(
                p, &p->secondaryWidgets[i],
                ((struct SceneHudSecondaryView *)p)->options[index].icon);
    }
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[2], p->selection);
    if (PauseMenu_IsEquipmentSelectionEnabled(p)) {
        hide(&p->extraWidgetsA[1]);
        hide(&p->extraWidgetsB[1]);
        hide(&p->extraWidgetsC[1]);
        hide(&p->extraWidgetsA[2]);
        hide(&p->extraWidgetsB[2]);
        hide(&p->extraWidgetsC[2]);
    } else if (PauseMenu_GetSelectedListEntryType(p)) {
        show(&p->extraWidgetsA[1]);
        show(&p->extraWidgetsB[1]);
        show(&p->extraWidgetsC[1]);
        for (i = 0; i < 3; i++) {
            if (i < p->tertiaryVisible)
                show(&p->tertiaryWidgets[i]);
            else
                hide(&p->tertiaryWidgets[i]);
        }
    } else {
        hide(&p->extraWidgetsA[1]);
        hide(&p->extraWidgetsB[1]);
        hide(&p->extraWidgetsC[1]);
        for (i = 0; i < 3; i++)
            hide(&p->tertiaryWidgets[i]);
    }
}
