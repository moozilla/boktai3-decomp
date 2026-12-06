#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
// sets the secondary gauge to 10 of 10 with a 300-frame timer and updates the transient stat gauge
void Hud_UpdateTransientStatGauge(struct SceneHudState *);

void Hud_ShowFullSecondaryGauge(void)
{
    struct SceneHudState *hud = gFieldHud;
    if (hud != NULL) {
        hud->secondaryGaugeValue = hud->secondaryGaugeMaximum = 10;
        hud->secondaryGaugeTimer = 300;
        hud->secondaryGaugeFlashTimer = 0;
        Hud_UpdateTransientStatGauge(hud);
    }
}
