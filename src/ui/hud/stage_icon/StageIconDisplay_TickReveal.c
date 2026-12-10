#include "ui/hud/stage_icon_display.h"
void StageIconDisplay_TickReveal(struct StageIconDisplay *display)
{
    if (!display->stateFrame)
        Sound_PlaySong(706);
    display->stateFrame++;
    if (display->stateFrame > 60) {
        if (display->revealedCount > 2) {
            s32 i;
            struct ProjectedDisplayEntry *indicator;
            Anim_LoadKeyframe(&display->icon, &display->resource, 50, 0);
            for (i = 0; i < 3; i++) {
                indicator = &display->indicators[i];
                indicator->flags |= 1;
            }
            StageIconDisplay_SetUpdate(display, StageIconDisplay_TickShake);
            StageIconDisplay_NotifyCompletion(display);
        } else {
            Sound_PlaySong(540);
            (display->indicators + display->revealedCount)->flags &= ~1;
            display->revealedCount++;
            display->stateFrame = 1;
        }
    }
}
