#include "engine/word_flags.h"
#include "scene/areas/area_effect.h"
void AreaEffect_HideSprites(struct AreaEffectManager *manager)
{
    if (manager->visible == 1) {
        s32 i;
        manager->visible = 0;
        for (i = 0; i < manager->count; i++) {
            if (manager->entries[i].hasSprite)
                manager->entries[i].sprite.flags |= 1;
        }
    }
    AreaEffect_AccumulatePlayerResource(
        manager, WordFlags_Test(&manager->player->statusFlags, 0x20) ? 2 : 0);
}
