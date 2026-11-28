#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

s32 MessageWindow_ShowMessage(s32);

void MenuSequence_SelectEntryMessage(struct SceneHudState *p)
{
    if ((s16)gGameState->savedX > 5)
        MessageWindow_ShowMessage((s16)gGameState->savedX + 56);
    else
        MessageWindow_ShowMessage(p->navigationPages[p->navigationPage].message);
}
