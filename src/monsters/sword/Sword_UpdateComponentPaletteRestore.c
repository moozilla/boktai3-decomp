#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateComponentPaletteRestore(struct SwordComponent *component)
{
    struct ContactSwarmGraphics *resource;
    if (--*(s16 *)&component->field128 == 0) {
        struct SwordTask *parent = component->parent;

        AnimData_SelectPaletteBank((void *)component->sprite.resource, parent->paletteBank);
        resource = component->sprite.resource;
        resource->paletteData = parent->palette;
        component->field168 = 0;
    }
}
