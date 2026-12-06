#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "player/player.h"
void SceneHud_RebuildPrimaryOptions(struct SceneHudState *);
void PauseMenu_RefreshEquipmentSlotIcons(struct SceneHudState *);
void SceneHud_RebuildSecondaryOptions(struct SceneHudState *);
void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *);
void PauseMenu_RefreshStatusPanel(struct SceneHudState *);
void Hud_SetElementGroupFlags(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Hud_RefreshActivePanel(struct SceneHudState *);
void SceneHud_RefreshControls(void)
{
    if (gFieldHud) {
        struct Player *owner = gPlayers[0];
        gFieldHud->actionOwner = owner;
        if (gFieldHud->actionOwner) {
            SceneHud_RebuildPrimaryOptions(gFieldHud);
            PauseMenu_RefreshEquipmentSlotIcons(gFieldHud);
            SceneHud_RebuildSecondaryOptions(gFieldHud);
            SceneHud_UpdateSecondaryWidgets(gFieldHud);
            if (gEngineFlags & 0x1000) {
                if (!gFieldHud->controlMode)
                    PauseMenu_RefreshStatusPanel(gFieldHud);
                Hud_SetElementGroupFlags(gFieldHud);
            } else if (!gFieldHud->controlMode) {
                SceneHud_RefreshWidgetVisibility(gFieldHud);
                Hud_RefreshActivePanel(gFieldHud);
            }
        }
    }
}
