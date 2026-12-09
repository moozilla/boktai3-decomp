#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"

void Armor_AcceleratePartReturnTurn(struct Motion0818Object *p)
{
    struct Motion0818Owner *parent = p->parent;
    s32 i;
    for (i = 0; i < (s8)p->done; i++) {
        p->rotation += p->turnDirection;
        if (p->rotation == 0x80) {
            Motion0818_SetAction(p, 1, 1);
            return;
        }
    }
    if (!(parent->tick & 7)) {
        if ((s8)++p->done > 6)
            p->done = 7;
    }
}
