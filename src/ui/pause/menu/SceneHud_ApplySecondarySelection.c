#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

s32 GameState_GetUnlockEntry(s32);
void Player_BeginIndexedAction(void *, s32);
void Player_BeginDescriptorAction(void *, s32);

void SceneHud_ApplySecondarySelection(struct SceneHudState *p)
{
    if (p->secondaryOptions[p->selection].enabled)
        Player_BeginIndexedAction(
            p->actionOwner,
            GameState_GetUnlockEntry(p->secondaryOptions[p->selection].unlockIndex));
    else
        Player_BeginDescriptorAction(p->actionOwner, p->secondaryOptions[p->selection].actionValue);
    *(s16 *)&gGameState->itemSlot = p->secondaryOptions[p->selection].value;
}
