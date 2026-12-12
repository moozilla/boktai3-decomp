#ifndef GUARD_WIRELESS_EQUIPMENT_H
#define GUARD_WIRELESS_EQUIPMENT_H

#include "system/game_state/game_state.h"

/* Actions 6 through 11 select the same six combinations for the visual
 * effect and the items dropped on contact. Other actions have no effect. */
static inline s16 WirelessGame_EquipmentEffectIndex(const struct GameState *state)
{
    return *(state->equipmentIds + state->selectedEquipmentSlot) - 6;
}

/* Both callers supply an action. The callee reads the live selection. */
s32 WirelessGame_GetSelectedEquipmentEffect(s32 action);

#endif
