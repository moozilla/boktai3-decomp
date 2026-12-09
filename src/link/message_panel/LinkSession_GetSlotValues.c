#include "global.h"
extern const u8 gLinkSessionBaseStats[], gLinkSessionBoostedStats[];
void LinkSession_GetSlotValues(s32 selected, s32 *a, s32 *b, s32 *c, s32 *d)
{
    *a = gLinkSessionBaseStats[0];
    *b = gLinkSessionBaseStats[1];
    *c = gLinkSessionBaseStats[2];
    *d = gLinkSessionBaseStats[3];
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
