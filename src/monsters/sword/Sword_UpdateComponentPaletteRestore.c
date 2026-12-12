#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateComponentPaletteRestore(struct SwordComponent *component)
{
    if (--component->motion.field128 == 0) {
        struct SwordTask *parent = component->motion.parent;

        struct ContactSwarmGraphics *graphics;
        AnimData_SelectPaletteBank(component->sprite.resource, parent->paletteBank);
        graphics = (void *)component->sprite.resource;
        graphics->paletteData = parent->palette;
        component->motion.field168 = 0;
    }
}
