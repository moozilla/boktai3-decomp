#include "global.h"

#include "engine/engine.h"
s32 Inventory_GetEquipmentId(s32);
void Inventory_SetEquipmentEntry(s32, const void *);
extern const u8 gEquipmentDefinitions[][32];
/* Script: finds item -f among the first 16 entries and gives it template -t
   (gEquipmentDefinitions, 32 bytes each); 1 if found (tentative). */
u32 Inventory_SetEntryFromScript(void)
{
    s32 id, t, i;
    if (!Script_SeekToKeyword('f'))
        return 0;
    id = Script_GetValue();
    if (!Script_SeekToKeyword('t'))
        return 0;
    t = Script_GetValue();
    for (i = 0; i <= 15; i++) {
        if (Inventory_GetEquipmentId(i) == id) {
            Inventory_SetEquipmentEntry(i, gEquipmentDefinitions[t]);
            return 1;
        }
    }
    return 0;
}
