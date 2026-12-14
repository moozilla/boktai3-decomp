#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"

void Armor_UpdatePartLungeDelay(struct ArmorLaunchPart *);

void Armor_AcceleratePartTurn(struct ArmorLaunchPart *p)
{
    struct ArmorLaunchGroup *parent = p->parent;
    s32 i;
    for (i = 0; i < (s8)p->done; i++) {
        p->rotation += p->turnDirection;
        if (p->rotation == p->targetRotation) {
            p->timer = 30;
            p->update = Armor_UpdatePartLungeDelay;
            return;
        }
    }
    if (!(parent->tick & 7)) {
        if ((s8)++p->done > 6)
            p->done = 7;
    }
}
