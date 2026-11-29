#include "global.h"
#include "monsters/armor/spinning_approach.h"

void Armor_UpdatePartPaletteRestore(struct Motion0818Object *p)
{
    s32 time = --p->paletteTimer;
    if (time == 0) {
        struct SpinningApproachOwner *owner = (struct SpinningApproachOwner *)p->parent;
        AnimData_SelectPaletteBank(p->drawable, owner->palette);
        p->paletteCallback = 0;
    }
}
