#include "global.h"
// Calls rfu_clearAllSlot and returns TRUE when the controller isParent byte (offset 0x30) is set
void rfu_clearAllSlot(void);

bool32 Wireless_ClearSlotsIfParent(u8 *p)
{
    if (p[0x30] != 0) {
        rfu_clearAllSlot();
        return TRUE;
    }
    return FALSE;
}
