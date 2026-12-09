#include "global.h"
#include "bosses/vanargand/vanargand_pair_state_layout.h"

static const u8 sVanargandPairTransitions[] = {0x1, 0x2, 0x3, 0x1, 0x3, 0x1, 0x2, 0x5, 0x2, 0x1,
                                               0x2, 0x3, 0x1, 0x4, 0x3, 0x2, 0x4, 0x5, 0x2, 0x5,
                                               0x2, 0x2, 0x3, 0x7, 0x2, 0x4, 0x7, 0x7, 0x0, 0x0,
                                               0x5, 0x2, 0x0, 0x8, 0x0, 0x2, 0xA, 0x9, 0x0, 0x0};
s32 __divsi3(s32, s32);
s32 ScenePair_CountPositiveCounters(void *);
void VanargandPair_SelectPairTransition(void *, const u8 table[][3]);

s32 VanargandPair_UpdatePairConditions(struct VanargandPairState *p)
{
    struct VanargandPairState *q = p;
    s32 quotient = __divsi3(p->gauge, 43);
    if (3 - quotient != p->level) {
        p->level = 3 - quotient;
        p->state = 9;
        p->cursor = 0;
    } else if (p->counter > 127) {
        p->state = 10;
        p->cursor = 0;
        p->counter = 0;
    }
    if (p->variant == 1) {
        u32 mode = q->mode;

        if (mode == 11) {
            s32 count = ScenePair_CountPositiveCounters(p->pair);

            if (count == 0) {
                if (p->state != 2 && p->state != 6 && p->state != 11 && p->state != 12 &&
                    p->state != 9) {
                    p->state = mode;
                    p->cursor = count;
                }
            }
        }
    }
    if (p->variant == 0 && q->mode == 3)
        p->transition = 6;
    else
        VanargandPair_SelectPairTransition(p, (const u8(*)[3])sVanargandPairTransitions);
    return 1;
}
