#include "global.h"

u32 Crc_Compute16(u32, u32, u32, u32);

u32 Crc_ComputeCcitt16(u32 a, u32 b, u32 c)
{
    return Crc_Compute16(a, b, c, 0x1021);
}
