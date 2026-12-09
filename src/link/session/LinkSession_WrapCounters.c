#include "global.h"
// resets each of three counters to zero once it reaches its limit in gLinkSessionCounterLimits (low confidence on owner)
extern const s32 gLinkSessionCounterLimits[];
struct S {
    u8 pad[0x1f8];
    u8 counters[3];
};

void LinkSession_WrapCounters(struct S *p)
{
    s32 i;
    for (i = 0; i <= 2; i++) {
        if (p->counters[i] >= gLinkSessionCounterLimits[i])
            p->counters[i] = 0;
    }
}
