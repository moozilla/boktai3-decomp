#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#define gStatTransferProfiles gUnk_08E60F80
struct StatTransferProfile {
    u8 data[16];
};
extern const struct StatTransferProfile gUnk_08E60F80[];
void PauseMenu_SmoothPoint(void *, void *, s32);
void GameState_EquipConsumableSlot(u32);
void Player_RefreshEquipmentWithOptions(void *, const void *, s32);
void SceneHud_UpdateStatComparison(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseInventory_ClearConsumableEffects(void *);
void PauseInventory_RefreshConsumableIcons(void *);
s32 Player_GetCandidateAttribute(s32, s32);
s32 Player_GetCurrentAttribute(s32);
s32 Inventory_GetConsumableId(u32);
void SceneHud_DrawComparisonBars(void *, s32, s32, s16 *);
void InventoryPanel_UpdateSelectedUnlock(void *, int, int, int, int);
void InventoryPanel_UpdateSelectedEquipment(void *, u32, u32, u32, u32);
void SceneHud_TickStatTransfer(struct SceneHudState *p)
{
    s16 differences[3];
    s32 i;
    if (!p->actionTransferDelay)
        Sound_PlaySong(0x38A);
    if (++p->actionTransferDelay < 12) {
        PauseMenu_SmoothPoint(&p->motionWidgets[0].position, &p->actionTargets[0],
                              12 - p->actionTransferDelay);
    } else {
        p->motionWidgets[0].flags |= 1;
        Sound_PlaySong(0x10C);
        GameState_EquipConsumableSlot(p->actionSelection);
        Player_RefreshEquipmentWithOptions(
            p->actionOwner, &gUnk_08E60F80[p->comparisonProfiles[gGameState->party[0]]], -1);
        Hud_SetInteractionCallback(p, SceneHud_UpdateStatComparison, 1);
        PauseInventory_ClearConsumableEffects(p);
        PauseInventory_RefreshConsumableIcons(p);
        for (i = 0; i < 3; i++) {
            s32 value = Player_GetCandidateAttribute(i, Inventory_GetConsumableId(p->actionCursor));
            differences[i] = value - Player_GetCurrentAttribute(i);
        }
        SceneHud_DrawComparisonBars(p, 10, 6, differences);
        InventoryPanel_UpdateSelectedUnlock(p, 8, 3, 0, 0);
        InventoryPanel_UpdateSelectedEquipment(p, 8, 4, 0, 0);
    }
}
