#include "global.h"
extern const u8 gLinkSessionSlotValuesA[], gLinkSessionSlotValuesB[];
void LinkSession_GetSlotValues(s32 selected, s32 *a, s32 *b, s32 *c, s32 *d)
{
    *a = gLinkSessionSlotValuesA[0];
    *b = gLinkSessionSlotValuesA[1];
    *c = gLinkSessionSlotValuesA[2];
    *d = gLinkSessionSlotValuesA[3];
    switch (selected) {
        case 2:
            *a = gLinkSessionSlotValuesB[0];
            break;
        case 0:
            *b = gLinkSessionSlotValuesB[1];
            break;
        case 1:
            *c = gLinkSessionSlotValuesB[2];
            break;
        case 3:
            *d = gLinkSessionSlotValuesB[3];
            break;
    }
}
