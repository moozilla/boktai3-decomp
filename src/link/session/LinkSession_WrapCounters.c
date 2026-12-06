#include "global.h"
// resets each of three counters to zero once it reaches its limit in gUnk_086108DC (low confidence on owner)
extern const s32 gUnk_086108DC[];
struct S {
    u8 pad[0x1f8];
    u8 counters[3];
};

void LinkSession_WrapCounters(struct S *p)
{
    s32 i;
    for (i = 0; i <= 2; i++) {
        if (p->counters[i] >= gUnk_086108DC[i])
            p->counters[i] = 0;
    }
}
