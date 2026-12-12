#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
void Lens_SetInventorySlot(s32 slot, s32 value);
void Lens_Equip(s32 value, s32 slot);
/* The name comes from the GCL key FE88 (太陽の実). This callback loads
 * the lens inventory from -w and its eight quick slots from -q. */
void SolarFruit_Command(void)
{
    s32 i, count;
    for (i = 0; i <= 7; i++)
        Lens_SetInventorySlot(i, -1);
    for (i = 0; i <= 7; i++)
        *(gGameState->equippedLensSlots + i) = -1;
    gGameState->selectedLensSlot = 0;
    if (Script_SeekToKeyword('n'))
        count = Script_GetValue();
    else
        count = 0;
    if (count > 0) {
        if (Script_SeekToKeyword('w'))
            for (i = 0; i < count; i++)
                Lens_SetInventorySlot(i, Script_GetValue());
        if (Script_SeekToKeyword('q'))
            for (i = 0; i <= 7; i++)
                Lens_Equip(Script_GetValue(), i);
    }
}
