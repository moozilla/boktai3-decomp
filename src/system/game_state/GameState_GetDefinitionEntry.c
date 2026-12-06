#include "global.h"
// Returns the 32-byte record at 08E60944 for an index up to 48 or null; the table's meaning is unknown
extern u8 gUnk_08E60944[][32];
u8 *GameState_GetDefinitionEntry(u32 index)
{
    if (index > 48)
        return 0;
    return gUnk_08E60944[index];
}
