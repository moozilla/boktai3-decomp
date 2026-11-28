#include "global.h"

s32 PauseMenu_GetEquipmentRowY(s32 a, s32 b, s32 c, s32 d, s32 e)
{
    s32 top = 0x88 - e * 3;
    return top - b * 24;
}
