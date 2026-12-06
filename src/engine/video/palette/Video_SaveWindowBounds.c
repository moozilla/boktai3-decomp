#include "global.h"
#include "engine/video/render.h"
// Saves the WIN0 or WIN1 H and V shadow values
void Video_SaveWindowBounds(s32 window)
{
    if (window == 0) {
        gSavedWindowShadow0 = gWindowShadow0;
        gSavedWindowShadow2 = gWindowShadow2;
    } else {
        gSavedWindowShadow3 = gWindowShadow3;
        gSavedWindowShadow1 = gWindowShadow1;
    }
}
