#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateBodyPaletteRestore(struct SwordTask *sword)
{
    if (--sword->field9C == 0) {
        struct ContactSwarmGraphics *graphics;
        AnimData_SelectPaletteBank(sword->sprite.resource, sword->paletteBank);
        graphics = (void *)sword->sprite.resource;
        graphics->paletteData = sword->palette;
        sword->fieldCEC = 0;
    }
}
