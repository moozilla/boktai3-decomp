#include "global.h"
#include "engine/engine.h"
#include "objects/wooden_crate/wooden_crate.h"

static inline void WoodenCrate_UpdateFlashPalette(struct WoodenCrate *crate)
{
    if (crate->flashTimer) {
        AnimData_SelectPaletteBank(crate->drawable, 0x192);
        --crate->flashTimer;
    } else {
        switch (crate->palette) {
            case 1:
                AnimData_SelectPaletteBank(crate->drawable, 0x1A0);
                break;
            case 0:
                AnimData_SelectPaletteBank(crate->drawable, 0x1A1);
                break;
        }
    }
}
void WoodenCrate_UpdatePaletteTimers(struct WoodenCrate *crate)
{
    struct WoodenCrate *self = crate;

    if (crate->collider.responseValue) {
        crate->collider.flags |= 4;
        --crate->collider.responseValue;
    } else {
        crate->collider.flags &= ~4;
    }
    if (self->flashTimer) {
        AnimData_SelectPaletteBank(crate->drawable, 0x192);
        --self->flashTimer;
    } else {
        switch (self->palette) {
            case 1:
                AnimData_SelectPaletteBank(crate->drawable, 0x1A0);
                break;
            case 0:
                AnimData_SelectPaletteBank(crate->drawable, 0x1A1);
                break;
        }
    }
}
