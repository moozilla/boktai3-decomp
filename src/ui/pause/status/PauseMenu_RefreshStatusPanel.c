#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void Hud_DrawHealthMeter(struct SceneHudState *, s32, s32, s32, s32);
void Hud_DrawEnergyMeter(struct SceneHudState *, s32, s32, s32, s32, s32, s32);
void Hud_DrawPlayerGauge(struct SceneHudState *, s32, s32);
void StatusPanel_ClearLowerRows(struct SceneHudState *);
void Hud_UpdateTimedStatusIcon(struct SceneHudState *);
void Hud_DrawStoredEnergyGauge(struct SceneHudState *, s32);
void Hud_UpdateCountdownDigits(struct SceneHudState *);
void StatusPanel_DrawFirstValue(struct SceneHudState *);
void StatusPanel_DrawSecondValue(struct SceneHudState *);
void PauseMenu_LoadAttributeIconFrame(struct SceneHudState *, void *, s32);
void PauseMenu_LoadFixedIconKeyframe(struct SceneHudState *, void *);
void PauseMenu_LoadEmptySlotFrame(struct SceneHudState *, void *);

void PauseMenu_RefreshStatusPanel(struct SceneHudState *p)
{
    s32 sel, icon;

    if (p->actionOwner && p->controlMode <= 2) {
        Hud_DrawHealthMeter(p, 0, 4, 1, 1);
        Hud_DrawEnergyMeter(p, 0, 4, 2, p->actionOwner->currentStatB, p->actionOwner->maximumStatB,
                            1);
        Hud_DrawPlayerGauge(p, 3, 3);
        StatusPanel_ClearLowerRows(p);
        Hud_UpdateTimedStatusIcon(p);
        Hud_DrawStoredEnergyGauge(p, p->controlMode);
        Hud_UpdateCountdownDigits(p);
        StatusPanel_DrawFirstValue(p);
        StatusPanel_DrawSecondValue(p);
        if (p->actionOwner->actionRequest.kind >= 0) {
            sel = p->primarySelection;
            icon = p->primaryOptions[sel].icon;
            if (icon > 5) {
                PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[sel], icon);
            } else if (!p->actionOwner->actionRequest.enabled) {
                if (p->primaryBlinkTimer == 0)
                    PauseMenu_LoadFixedIconKeyframe(p, &p->primaryWidgets[sel]);
                else if (p->primaryBlinkTimer == 30)
                    PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[sel], icon);
                if (++p->primaryBlinkTimer >= 60)
                    p->primaryBlinkTimer = 0;
            } else if (p->actionOwner->actionRequest.latched) {
                if (++p->actionTransferDelay & 1)
                    PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[p->primarySelection],
                                                     p->primaryOptions[p->primarySelection].icon);
                else
                    PauseMenu_LoadEmptySlotFrame(p, &p->primaryWidgets[p->primarySelection]);
            } else {
                PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[sel], icon);
            }
        }
    }
}
