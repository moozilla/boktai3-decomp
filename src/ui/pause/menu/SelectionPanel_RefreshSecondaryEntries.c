#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_LoadStatusIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
void PauseMenu_LoadIndexedIconKeyframe(struct SceneHudState *, struct AnimSprite *, s32);

void SelectionPanel_RefreshSecondaryEntries(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        s32 index = i + p->tertiarySelection;
        if (index >= p->tertiaryVisible)
            index -= p->tertiaryVisible;
        PauseMenu_LoadStatusIconFrame(p, &p->tertiaryWidgets[i], p->tertiaryOptions[index].icon);
    }
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[1], p->tertiarySelection);
}
