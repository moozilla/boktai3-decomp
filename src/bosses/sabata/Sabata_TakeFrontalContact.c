#include "global.h"
#include "bosses/sabata/sabata.h"

s32 Sabata_TakeFrontalContact(struct Sabata *p)
{
    s32 r;
    if (p->frontalContact == 0) {
        r = 0;
    } else {
        p->frontalContact = 0;
        r = 1;
    }
    return r;
}
