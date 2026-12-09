#include "global.h"
static const u8 sLinkSessionBaseStats[] = {0x32, 0x1E, 0xA, 0x28};
extern const u8 gLinkSessionBoostedStats[];
void LinkSession_GetSlotValues(s32 selected, s32 *a, s32 *b, s32 *c, s32 *d)
{
    *a = sLinkSessionBaseStats[0];
    *b = sLinkSessionBaseStats[1];
    *c = sLinkSessionBaseStats[2];
    *d = sLinkSessionBaseStats[3];
    switch (selected) {
        case 2:
            *a = gLinkSessionBoostedStats[0];
            break;
        case 0:
            *b = gLinkSessionBoostedStats[1];
            break;
        case 1:
            *c = gLinkSessionBoostedStats[2];
            break;
        case 3:
            *d = gLinkSessionBoostedStats[3];
            break;
    }
}
