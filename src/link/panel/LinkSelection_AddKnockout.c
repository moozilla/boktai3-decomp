#include "global.h"
// Increments a participant positive result counter clamped to 0..20; CoffinBike_UpdateDefeatEffects calls it for the opponent of the defeated participan
// Increments a participant negative result counter clamped to 0..20; called for the defeated participant
struct LinkResults {
    u8 pad0[0x154];
    u16 positive[2];
    u16 negative[2];
};

static inline u8 Valid(s32 i)
{
    if (i < 0)
        return 0;
    if (i > 1)
        return 0;
    return 1;
}

static inline u16 LinkResults_LimitCounter(u16 value, s32 min, s32 max)
{
    if (value > max)
        value = max;
    else if (value < min)
        value = min;
    return value;
}

// Tentative: increments one side's positive result counter, then caps it at 20.
void LinkSelection_AddKnockout(struct LinkResults *p, s32 i)
{
    if (p && Valid(i)) {
        p->positive[i]++;
        p->positive[i] = LinkResults_LimitCounter(p->positive[i], 0, 20);
    }
}

// Tentative: increments one side's negative result counter, then caps it at 20.
void LinkSelection_AddDefeat(struct LinkResults *p, s32 i)
{
    if (p && Valid(i)) {
        p->negative[i]++;
        p->negative[i] = LinkResults_LimitCounter(p->negative[i], 0, 20);
    }
}
