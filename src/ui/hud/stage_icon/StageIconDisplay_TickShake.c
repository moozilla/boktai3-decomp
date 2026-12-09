#include "ui/hud/stage_icon_display.h"
#include "engine/ram.h"
extern const u16 gEffectRandomSamples[];
void StageIconDisplay_TickShake(struct StageIconDisplay *display)
{
    u32 sample, ySample;
    if (!display->stateFrame)
        Sound_PlaySong(707);
    if (display->stateFrame < 8) {
        gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
        sample = gEffectRandomSamples[gEffectRandomTableIndex];
        display->icon.position.x = (sample & 3) - 2;
        gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
        ySample = gEffectRandomSamples[gEffectRandomTableIndex];
        display->icon.position.y = (ySample & 3) - 2;
    } else if (display->stateFrame == 8) {
        display->icon.position.x = 0;
        display->icon.position.y = 0;
    }
    if (++display->stateFrame > 29)
        Task_Kill(display);
}
