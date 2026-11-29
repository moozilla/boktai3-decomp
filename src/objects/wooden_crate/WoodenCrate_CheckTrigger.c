#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

u8 WoodenCrate_HasFlags(struct WoodenCrate *, s32);
void WoodenCrate_BeginToggleAnimation(struct WoodenCrate *);

void WoodenCrate_CheckTrigger(struct WoodenCrate *crate)
{
    if (WoodenCrate_HasFlags(crate, 4)) {
        if (crate->originalFlags & 1) {
            if (WoodenCrate_HasFlags(crate, 1))
                return;
        } else {
            if (WoodenCrate_HasFlags(crate, 2))
                return;
        }
        crate->collider.flags |= 4;
        if (!WoodenCrate_HasFlags(crate, 8) && crate->triggerTime <= crate->triggerCount) {
            crate->collider.responseValue = 24;
            WoodenCrate_BeginToggleAnimation(crate);
        }
    }
}
