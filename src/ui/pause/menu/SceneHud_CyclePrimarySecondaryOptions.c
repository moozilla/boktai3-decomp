#include "global.h"
#include "engine/video/palette_pulse.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "engine/video/render.h"

void SelectionPanel_RefreshVisibleEntries(struct SceneHudState *);
void SceneHud_RefreshSecondaryOptions(struct SceneHudState *);
void SceneHud_TickWidgetSlides(struct SceneHudState *);
void SceneHud_CyclePrimarySecondaryOptions(struct SceneHudState *p)
{
    if ((gPadState[1] & 0x200) && !p->primarySlideTimer && p->primaryVisible > 1) {
        Sound_PlaySong(0x10B);
        if (++p->primarySelection >= p->primaryVisible)
            p->primarySelection = 0;
        *p->primarySelectionOutput = p->primaryOptions[p->primarySelection].value;
        p->primarySlideTimer = 8;
        SelectionPanel_RefreshVisibleEntries(p);
    }
    if ((gPadState[1] & 0x100) && !p->secondarySlideTimer && p->secondaryCount > 1) {
        Sound_PlaySong(0x10B);
        if (++p->selection >= p->secondaryCount)
            p->selection = 0;
        *(s16 *)&gGameState->unk50 =
            ((struct SceneHudSecondaryView *)p)->options[p->selection].value;
        p->secondarySlideTimer = 8;
        SceneHud_RefreshSecondaryOptions(p);
    }
    SceneHud_TickWidgetSlides(p);
    Palette_UpdateHighlightPulse(gBgPaletteBank13Color2, &p->unknown13F0);
}
