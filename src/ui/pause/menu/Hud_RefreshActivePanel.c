#include "global.h"
#include "player/player.h"
#include "ui/pause/scene_hud_display.h"

void Hud_DrawHealthMeter(struct SceneHudState *, s32, s32, s32, s32);
void Hud_DrawEnergyMeter(struct SceneHudState *, s32, s32, s32, s32, s32, s32);
void Hud_DrawPlayerGauge(struct SceneHudState *, s32, s32);
void Hud_DrawWarningMeter(struct SceneHudState *, s32, s32, s32);
void Hud_UpdateTimedStatusIcon(struct SceneHudState *);
void Hud_UpdateTransientStatGauge(struct SceneHudState *);
void Hud_DrawStoredEnergyGauge(struct SceneHudState *, s32);
void SelectionPanel_UpdateBlink(struct SceneHudState *);
void PauseMenu_UpdateSelectedEquipmentIcons(struct SceneHudState *);
void Hud_UpdateCountdownDigits(struct SceneHudState *);

/* HUD interpretation and descriptive names are tentative. */
void Hud_RefreshActivePanel(struct SceneHudState *hud)
{
    if (hud->actionOwner && hud->controlMode != 7 && hud->controlMode <= 2) {
        Hud_DrawHealthMeter(hud, 0, 4, 1, 1);
        Hud_DrawEnergyMeter(hud, 0, 4, 2, hud->actionOwner->currentStatB,
                            hud->actionOwner->maximumStatB, 1);
        Hud_DrawPlayerGauge(hud, 3, 3);
        Hud_DrawWarningMeter(hud, 0, 9, 0x12);
        Hud_UpdateTimedStatusIcon(hud);
        if (hud->controlMode == 0)
            Hud_UpdateTransientStatGauge(hud);
        else
            Hud_DrawStoredEnergyGauge(hud, hud->controlMode);
        SelectionPanel_UpdateBlink(hud);
        PauseMenu_UpdateSelectedEquipmentIcons(hud);
        Hud_UpdateCountdownDigits(hud);
    }
}
