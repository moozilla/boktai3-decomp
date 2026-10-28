#include "global.h"
#include "scene_hud_display.h"
#include "engine.h"
#include "ram.h"
#include "player.h"
#define gSceneHud (*(struct SceneHudState **)&gFieldHud)
void SceneHud_RebuildPrimaryOptions(struct SceneHudState *);
void PauseMenu_RefreshEquipmentSlotIcons(struct SceneHudState *);
void sub_08168850(struct SceneHudState *);
void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *);
void PauseMenu_RefreshStatusPanel(struct SceneHudState *);
void Hud_SetElementGroupFlags(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Hud_RefreshActivePanel(struct SceneHudState *);
void SceneHud_RefreshControls(void)
{
    if (gSceneHud) {
        struct Player *owner = gPlayers[0];
        gSceneHud->actionOwner = owner;
        if (gSceneHud->actionOwner) {
            SceneHud_RebuildPrimaryOptions(gSceneHud);
            PauseMenu_RefreshEquipmentSlotIcons(gSceneHud);
            sub_08168850(gSceneHud);
            SceneHud_UpdateSecondaryWidgets(gSceneHud);
            if (gEngineFlags & 0x1000) {
                if (!gSceneHud->controlMode)
                    PauseMenu_RefreshStatusPanel(gSceneHud);
                Hud_SetElementGroupFlags(gSceneHud);
            } else if (!gSceneHud->controlMode) {
                SceneHud_RefreshWidgetVisibility(gSceneHud);
                Hud_RefreshActivePanel(gSceneHud);
            }
        }
    }
}
