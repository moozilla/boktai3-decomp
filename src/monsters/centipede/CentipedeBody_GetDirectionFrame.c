#include "global.h"

/* The animation row for a heading: one of eight 32-unit sectors (sector 0 covers headings
 * 0x90-0xAF). Sectors 5 to 7 reuse rows 3 to 1 drawn mirrored. */
void CentipedeBody_GetDirectionFrame(u16 direction, s32 *row, s32 *mirrored)
{
    s32 sector = ((direction + 0x70) >> 5) & 7;
    if (sector > 4) {
        *row = 8 - sector;
        *mirrored = 1;
    } else {
        *row = sector;
        *mirrored = 0;
    }
}
