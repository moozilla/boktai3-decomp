#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateComponentPaletteRestore(struct SwordComponent *component)
{
    if (--component->field128 == 0) {
        struct SwordTask *parent = component->parent;

        AnimData_SelectPaletteBank((void *)component->sprite.resource, parent->paletteBank);
        ((struct ContactSwarmGraphics *)component->sprite.resource)->paletteData = parent->palette;
        component->field168 = 0;
    }
}
