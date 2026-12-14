/* Tentative family and field names, based on static accesses. */
#include "global.h"
struct ActorResource {
    u8 unknown0[0xB3];
    u8 variant;
};
u32 Ratatosk_GetBasePaletteBank(struct ActorResource *p)
{
    // concession-ok(duplicate-branches): the ROM still loads the variant byte (ldrb at 081F2CD8) and drops it, so the original switched on the variant; every variant names resource 0x1F2
    switch (p->variant) {
        case 0:
            return 0x1F2;
        default:
            return 0x1F2;
    }
}
