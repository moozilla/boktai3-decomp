#include "global.h"
#include "monsters/armor/spinning_approach.h"

void Armor_UpdatePartPaletteRestore(struct ArmorLaunchPart *p)
{
    s32 time = --p->paletteTimer;
    if (time == 0) {
        struct ArmorLaunchGroup *owner = p->parent;
        AnimData_SelectPaletteBank(p->spriteResource, owner->palette);
        p->paletteCallback = 0;
    }
}
