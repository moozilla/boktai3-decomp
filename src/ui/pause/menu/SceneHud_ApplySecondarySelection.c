#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

s32 Frame_GetAction(s32);
void Player_BeginIndexedAction(void *, s32);
void Player_BeginDescriptorAction(void *, s32);

void SceneHud_ApplySecondarySelection(struct SceneHudState *p)
{
    if (p->secondaryOptions[p->selection].enabled)
        Player_BeginIndexedAction(
            p->actionOwner, Frame_GetAction(p->secondaryOptions[p->selection].inventoryIndex));
    else
        Player_BeginDescriptorAction(p->actionOwner, p->secondaryOptions[p->selection].actionValue);
    *(s16 *)&gGameState->itemSlot = p->secondaryOptions[p->selection].value;
}
