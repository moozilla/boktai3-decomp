#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateBodyPaletteRestore(struct SwordTask *sword)
{
    struct ContactSwarmGraphics *resource;
    if (--sword->field9C == 0) {
        AnimData_SelectPaletteBank((void *)sword->sprite.resource, sword->paletteBank);
        resource = sword->sprite.resource;
        resource->paletteData = sword->palette;
        sword->fieldCEC = 0;
    }
}
