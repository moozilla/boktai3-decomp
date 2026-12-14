#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* The palette bank of the body: 0x1F2 for the fighting and the cutscene (locked) Ratatosk
 * alike. */
u32 Ratatosk_GetBasePaletteBank(struct Ratatosk *p)
{
    // concession-ok(duplicate-branches): the ROM still loads the locked byte (ldrb at 081F2CD8) and drops it, so the original switched on it; both cases name bank 0x1F2
    switch (p->base.locked) {
        case 0:
            return 0x1F2;
        default:
            return 0x1F2;
    }
}
