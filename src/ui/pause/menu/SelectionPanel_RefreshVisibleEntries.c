#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_LoadAttributeIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
void PauseMenu_LoadIndexedIconKeyframe(struct SceneHudState *, struct AnimSprite *, s32);

void SelectionPanel_RefreshVisibleEntries(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        s32 index = i + p->primarySelection;
        if (index >= p->primaryVisible)
            index -= p->primaryVisible;
        PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[i], p->primaryOptions[index].icon);
    }
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[0], p->primarySelection);
}
