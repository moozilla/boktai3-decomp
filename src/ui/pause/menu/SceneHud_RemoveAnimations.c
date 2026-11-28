#include "global.h"
#include "ui/pause/scene_hud_display.h"

void SceneHud_RemoveAnimations(struct SceneHudState *p)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Anim_Remove(&p->primaryWidgets[i]);
        Anim_Remove(&p->secondaryWidgets[i]);
        Anim_Remove(&p->tertiaryWidgets[i]);
    }
    for (i = 0; i < 3; i++) {
        Anim_Remove(&p->extraWidgetsA[i]);
        Anim_Remove(&p->extraWidgetsB[i]);
        Anim_Remove(&p->extraWidgetsC[i]);
    }
}
