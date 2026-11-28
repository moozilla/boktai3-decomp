#include "scene/areas/area_effect.h"
void Sprite_Remove(void *);
s32 AreaEffect_DestroyLink(struct AreaEffectManager *manager)
{
    s32 i;
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].hasSprite)
            Sprite_Remove(&manager->entries[i].spriteFlags);
    }
    gAreaEffectManager = NULL;
    return 0;
}
