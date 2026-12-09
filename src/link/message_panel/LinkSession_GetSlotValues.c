#include "global.h"
static u8 sLinkSessionBaseStats[] = {0x32, 0x1E, 0xA, 0x28};
static u8 sLinkSessionBoostedStats[] = {0x5A, 0x3C, 0x3C, 0x3C};
void LinkSession_GetSlotValues(s32 selected, s32 *a, s32 *b, s32 *c, s32 *d)
{
    *a = sLinkSessionBaseStats[0];
    *b = sLinkSessionBaseStats[1];
    *c = sLinkSessionBaseStats[2];
    *d = sLinkSessionBaseStats[3];
    switch (selected) {
        case 2:
            *a = sLinkSessionBoostedStats[0];
            break;
        case 0:
            *b = sLinkSessionBoostedStats[1];
            break;
        case 1:
            *c = sLinkSessionBoostedStats[2];
            break;
        case 3:
            *d = sLinkSessionBoostedStats[3];
            break;
    }
}
