#include "global.h"
// True for ids 40-44 and 47 and 48; the purpose of this id set is unknown

bool32 Inventory_IsSpecialItemId(s32 id)
{
    if (id == 40 || id == 47 || id == 48 || id == 41 || id == 42 || id == 43 || id == 44)
        return TRUE;
    return FALSE;
}
