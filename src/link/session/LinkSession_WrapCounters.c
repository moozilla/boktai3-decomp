#include "global.h"
// resets each of three counters to zero once it reaches its limit in sLinkSessionCounterLimits (low confidence on owner)
static const s32 sLinkSessionCounterLimits[] = {2, 3, 4};
struct S {
    u8 pad[0x1f8];
    u8 counters[3];
};

void LinkSession_WrapCounters(struct S *p)
{
    s32 i;
    for (i = 0; i <= 2; i++) {
        if (p->counters[i] >= sLinkSessionCounterLimits[i])
            p->counters[i] = 0;
    }
}
