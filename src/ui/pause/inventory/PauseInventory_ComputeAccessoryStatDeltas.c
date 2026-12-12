#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
// accumulates the accessory effects for an item and writes the three stat deltas against the current values (zero for an empty slot)
s32 Inventory_GetAccessoryId(s32);
void PauseInventory_AccumulateAccessoryEffects(s32, u16 *);
void PauseInventory_ComputeAccessoryStatDeltas(struct SceneHudState *hud, s32 item, s16 *out)
{
    s16 totals[3]; /* cleared and never read: the ROM keeps the stack stores */
    s32 i;

    for (i = 0; i < 3; i++) {
        hud->comparisonDeltas[i] = 0;
        totals[i] = 0;
    }
    if (Inventory_GetAccessoryId(item) != -1) {
        PauseInventory_AccumulateAccessoryEffects(item, hud->comparisonDeltas);
        for (i = 0; i < 3; i++)
            out[i] = hud->comparisonDeltas[i] - hud->actionOwner->equipmentState.bonus[i];
    } else {
        for (i = 0; i < 3; i++)
            out[i] = 0;
    }
}
